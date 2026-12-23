# Runtime

**Status:** Open — phases 2, 4, 5 to be verified
**About:** The backend-neutral runtime: plugin interfaces, kernel registry, the in-order queue and its marks, USM, buffers, device selection and failure tracking
**Modules:** `modules/foundation/dynamic_library/`, `modules/foundation/worker_pool/`, `modules/foundation/logging/`, `modules/foundation/status/`, `modules/runtime/`

## Problem

The consumers submit many small commands, and they measure what each costs. sushiruntime's
`graph_runtimes` comparison runs five GPU workloads through its chain layer, which submits every
step as a kernel on an in-order SYCL queue, and through its replay layer, which launches a recorded
SYCL graph, and it sets both against raw CUDA, Taskflow and Kokkos on the RTX 3080 Ti
(`docs/reference/BENCHMARKS.md` of sushiruntime). Every microsecond between `parallel_for` and the
driver's launch call shows up in those rows.

The runtime also has to find devices behind more than one driver API, allocate unified shared
memory (USM), run commands in order or by their dependencies, run host tasks among device work,
mark points in a queue's order, report errors that happen after a call has returned, and accept
device images from binaries that load and unload while the program runs. The SYCL surface lets any
thread call any of it, and the direct interface gives each queue one owner (API).

The consumers' hot paths narrow the problem. They allocate with USM, so there every dependency is
the queue's order or a mark the program names. A program that uses buffers names the data each
command touches, and the runtime has to work out the order and the transfers from that, without
costing the USM path anything.

## Solution

**Backends are plugins.** Each backend is a shared library that implements the interfaces of
`runtime/backend_interface`. The runtime loads every `sushisycl_backend_*` library found beside its
own; a plugin whose driver library is missing reports no device and logs one INFO line. A new
backend is a new library, and no runtime code changes.

**The runtime's queue is in order, has one caller at a time, and submits at once.**
`runtime/submission`'s `InOrderQueue` issues each command to its backend stream on the calling
thread before returning. The command refers to the kernel object in place, and nothing is allocated
on this path. Each kind of command is a type that gives itself to the stream and says whether it
still runs after a failure, so a new kind adds a type and edits no queue code. One thread at a time
calls a queue: the direct interface's `Queue` has one owner, and the SYCL queue serialises its
callers with its own lock (API).

**A held queue hands off under its FIFO's lock, sealed by a pre-hold marker.** Only the caller sets
a queue's held flag, when it submits a host task or runs after a held mark. Before setting the flag,
the caller records one backend marker (`pre_hold_marker`, carrying `pre_hold_seq = last_issued_seq`)
on the stream and exposes it to `api/events`. A host-task thread waits on `pre_hold_marker` before
invoking the user task so prior device work completes before the host task reads its outputs, and
any lazy SYCL event with `seq <= pre_hold_seq` binds directly to `pre_hold_marker` instead of
blocking behind the later hold (API). A thread that releases the hold, the host-task thread of this
queue or of the queue whose mark it waited for, drains the FIFO under the FIFO's lock, propagates
any upstream failure into this queue's failure cell before issuing queued work, issues the commands,
and clears the flag under the same lock. An issue reads the flag with one acquire load. Clear, it
issues to the stream; set, it takes the FIFO's lock, reads the flag again under it, and joins the
FIFO if the flag is still set. Every call to the stream is thus ordered after the one before,
whichever thread makes it, and a command can neither join a FIFO nobody drains nor pass one that
holds earlier commands. No command waits for a scheduler: USM commands depend on nothing the runtime
has to find, and a command with accessors has its dependencies found on the submitting thread. The
runtime has no out-of-order queue; the SYCL surface builds one from in-order queues, marks and
standalone host tasks (API).

**A mark is recorded when it is asked for.** `mark()` records a backend marker after every command
issued so far and returns it with the queue's sequence number, and `after(mark)` makes the stream
wait for it. A stream waits only for markers of its own backend, so the calling thread waits for any
other mark, and also when the stream refuses. No command records a marker of its own. `InOrderQueue`
also keeps an atomic `completed()`, advanced on every drain and marker completion, so waits or
queries on already completed commands return without touching the stream. A mark taken while the
queue is held behind a host task cannot be recorded yet: it is recorded when the held commands are
issued, and a queue told to run after it holds its own commands until then. A timed queue records a
marker with timing at every mark. The SYCL surface builds its events on marks (API).

**A host task runs on a host-task thread, and the queue holds what follows it.** The runtime root
owns a pool of host-task threads, one per hardware thread. On an in-order queue, the host-task
thread waits on `pre_hold_marker`, runs the task, and then issues the commands waiting in the
queue's FIFO. For an out-of-order SYCL queue, `runtime/submission` also provides a standalone host
task that waits on a list of marks, runs the task and fulfils its own held mark without occupying
any device lane (API). Marks taken behind a host task are valid at once and are recorded when the
held commands are issued. The task may call any SYCL or driver function, which a driver callback
such as `cuLaunchHostFunc` forbids, with one exception: a wait on its own queue, or on a mark held
behind it, would wait for itself. Each hold records the set of host-task ids it transitively waits
for and merges those sets through every mark it passes on, so joining two held marks catches cycles
through either upstream task. It refuses each such wait with `Status::SelfWait`, which the SYCL
surface throws as `errc::invalid` and the direct interface treats as a broken precondition. A host
task that blocks in any other SushiSYCL wait lends its thread up to a bounded pool cap (four times
the hardware thread count) so nested waits cannot exhaust either the pool or OS threads; blocking
inside a host task on a non-SushiSYCL primitive such as `std::future` cannot lend its thread and
remains the caller's responsibility.

**Buffers sit beside the queue, never on the USM path.** `runtime/buffers` keeps, per buffer, which
memory holds current data and which command last wrote and read each region. A command with
accessors locks its buffers, turns those entries into marks and transfers, and is then issued like
any other. Page [BUFFERS](BUFFERS.md) holds the rules, the order of the locks and the costs.

**Ruling: one runtime object per process.** `sycl::device::get_devices()` and `sycl::queue{}` take
no argument that could carry a runtime, so the SYCL interface needs a root it reaches without one.
`runtime/runtime_root` holds the `Runtime`, the only global. Everything under it takes its
dependencies through constructors, so a test builds its own `Runtime` over a fake backend. The
doctrine forbids a singleton; this one was accepted on 2026-12-19 under the owner's delegation,
because the specification's free functions leave no other way to reach a runtime and the root only
composes.

**Ruling: the runtime does no backend work while a binary loads or unloads, and none at process
exit.** A consumer's image registration object is a global. In a DLL the C run-time calls the
constructors and destructors of globals from `DllMain`, under the loader lock, where Microsoft
forbids loading a library or synchronising with another thread
([DllMain](https://learn.microsoft.com/en-us/windows/win32/dlls/dllmain), [best
practices](https://learn.microsoft.com/en-us/windows/win32/dlls/dynamic-link-library-best-practices)).
Four rules follow:

- Building the root loads no plugin. The plugins are loaded and the devices listed at the first
  call that asks for a device, so a registration only records the binary's anchor and its images
  under the registry's lock.
- The registry's lock is never held across a backend call or a library load. Resolution reads the
  image under the lock, loads the module without it and publishes the handle under it again, so an
  unregistration under the loader lock never waits for a thread that waits for the loader lock.
- Unregistering drops the binary's records and moves the modules loaded from its images to a
  release list, which the runtime empties at its next call made outside a loader lock. It waits for
  nothing, so a program drains every queue that ran the binary's kernels before it unloads the
  binary, as it would before unloading any code still in use.
- The root is never destroyed. When it is built, `foundation/dynamic_library` pins the runtime's
  own library until the process ends: `GetModuleHandleExW` with `GET_MODULE_HANDLE_EX_FLAG_PIN` on
  Windows, `dlopen` with `RTLD_NOLOAD | RTLD_NODELETE` on Linux. At exit the operating system
  reclaims the driver's resources. Microsoft's guidance frees resources only when a DLL is unloaded
  dynamically, since at process termination every other thread is already gone, and DPC++ skips its
  teardown at process termination on Windows for the same reason
  ([global_handler.cpp](https://github.com/intel/llvm/blob/sycl/sycl/source/detail/global_handler.cpp)).

A SYCL object that a DLL's own global constructor builds still runs under the loader lock, and its
first device query loads the plugins there, so a DLL builds its queues after it has loaded.

## Literature review

- **AdaptiveCpp's instant submission.** For an in-order queue over USM, AdaptiveCpp bypasses its
  dependency graph and issues to the backend from the submitting thread, and its coarse-grained
  events property skips the native event per command
  ([performance guide](https://adaptivecpp.github.io/AdaptiveCpp/performance/)). SushiSYCL makes
  that path the only one, since its runtime queue is in order, and records a marker only when one
  is asked for, so no property is needed.
- **DPC++ and Unified Runtime.** The SYCL runtime of intel/llvm submits through Unified Runtime's C
  adapters. Intel added `sycl_ext_oneapi_enqueue_functions`
  ([spec](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_oneapi_enqueue_functions.asciidoc))
  so a program can submit without receiving an event, because the event costs time on every
  command. SushiSYCL implements that extension (EXTENSIONS) and also records no marker for an event
  nobody uses.
  Unified Runtime itself was set aside as the backend layer: its adapters bring their own event and
  handle model, and SushiSYCL needs control of exactly that.
- **liboffload** ([LLVM offload](https://github.com/llvm/llvm-project/tree/main/offload)) exposes
  the `ol*` interface over cuda, amdgpu, level_zero and host plugins. On Windows it builds only the
  level_zero and host plugins, so it cannot reach the owner's GPU; Open question 1.
- **SYCL-Bench** (Lal et al., Euro-Par 2020) and **SYCL-Bench 2020** (Crisci et al., IWOCL 2024)
  measure runtime overhead and SYCL 2020 features across implementations; their microbenchmarks
  are the outside check of FIRST_RELEASE's numbers.
- **Kokkos** (Trott et al., "Kokkos 3", IEEE TPDS 2022) maps an execution space instance to a CUDA
  stream, as SushiSYCL maps an in-order queue. **Taskflow** (Huang et al., IEEE TPDS 2022) builds
  CUDA graphs from a task graph; both are contenders in sushiruntime's comparison.
- **CUDA Driver API** ([NVIDIA](https://docs.nvidia.com/cuda/cuda-driver-api/)): `cuLaunchKernel`
  copies kernel parameters at the call, so the kernel object needs to live only until it returns;
  `cuLaunchHostFunc` forbids driver calls inside its callback, which rules it out for host tasks.

## Design

### Plugin interfaces

`runtime/backend_interface` holds abstract classes with no data, each one role:

| Interface | Role |
| --- | --- |
| `Backend` | Names the backend, gives its `sycl::backend` number and finds its platforms with their devices |
| `Device` | Answers the info queries and aspects of one device, by the keys of `runtime/device_info`, and opens its context |
| `Context` | Creates the device's streams and markers, holds its memory and its kernel loader, and outlives them all |
| `Stream` | One in-order lane: launch, copy, strided copy, 1/2/4-byte set, wait for a marker, record a marker, synchronise |
| `Marker` | A point in a stream: query, wait, elapsed time when timed |
| `Memory` | Allocate and free device, shared and host USM; answer what a pointer is |
| `KernelLoader` | Take the form of a kernel the device runs, out of all its program carries, and return a handle; release an image |

`Stream` is one role: every user of a lane enqueues to it and waits for its end. A feature only some
backends have is a capability interface, asked for by type: `context.capability<GraphCapability>()`
returns a pointer or null. Graphs, external memory, external semaphores, peer access, cooperative
launch and ordered memory are capabilities, each declared in the runtime module of its feature, so a
backend implements the ones it supports and the interfaces stay narrow.

A device query is a typed key of `runtime/device_info`. That module holds the key and value types
and the keys of SYCL 2020's own queries; a module that adds queries, such as an extension, declares
its keys in a runtime module of its own, and a device answers a key it does not know with
`unsupported`. Adding a query edits no existing module.

The plugin entry point is `sushisycl_backend_entry(std::uint32_t abi_version, Backend** backend)`,
with C linkage. It returns the ABI version the plugin was built for and hands over a backend only when
that is the version it was given, so neither side touches an object of the other's version. The
runtime and its plugins come from the same build, and a plugin built for another ABI version is
left out with one line naming the plugin's path and both versions. A backend's object is gone before
its library is unloaded.

### The launch path

`launch(queue, range.in_groups<256>(), kernel)` on a direct queue over CUDA:

1. `launch` builds a `LaunchCommand` on the stack: the kernel's slot, a pointer to the launch
   argument and its size, the ranges, the group size, the dynamic local memory, and the capability
   that performs the launch when an option names one (API, page DIRECT).
2. `InOrderQueue::issue` reads the held flag, gives the command its sequence number and calls
   `Stream::launch`.
3. The CUDA stream reads the slot's handle (one atomic load after the first launch) and calls
   `cuLaunchKernel` with the kernel object as the single by-value parameter.

The path allocates nothing and takes no lock. It makes two virtual calls and checks the calling
thread's active CUDA context through `cuCtxGetCurrent` (BACKENDS). `sycl::queue::parallel_for` adds
the SYCL queue's lock and the event value with one more reference on the queue (API). A model of
both paths added at most 0.1 µs to a bare `cuLaunchKernel` (FIRST_RELEASE, The spike); API phase 5
measures the core and SYCL launch paths against a bare `cuLaunchKernel` loop on the same stream. A
command that has to outlive the call (held behind a host task, or recorded into a graph) copies the
kernel object into the queue's arena of fixed blocks, which it reuses.

### Marks

A command is held (in a FIFO, not issued), issued or complete, and the queue tells which from its
sequence number. A mark is a counted share of a record with a backend marker, the sequence number it
follows and the failure cell of its run. Each queue pools its own records, so a mark takes no lock
another queue holds, and it records the marker that has been free longest again once its point is
reached. The pool also holds `completed()` and lives as long as the queue or one of its marks, so a
mark depends on the pool and never on the queue, and it may outlive the queue. A queue has one owner
and ends on that owner's thread once its commands have ended. A queue told to run after another's
mark remembers that run's cell and the sequence number, never the mark. Waiting on a held mark waits
for its issue, then for its marker. Draining a queue synchronises the stream directly. A held mark
is fulfilled by whoever holds it: the end of a host task, the drain of another queue's FIFO, or the
end of a host accessor (page BUFFERS).

### USM and memory commands

Allocations go to the context's `Memory`, from the SYCL `malloc_*` functions and from the direct
arrays. `runtime/usm` declares `OrderedMemoryCapability`, which allocates and frees in a stream's
order; where a context lacks it, and for host and shared memory, `UsmHeap` frees later instead, once
a mark recorded at the free is reached. It checks its list of such frees before every allocation and
when the layer that drains a queue asks, since a queue does not know the heap. An allocation that
finds no memory waits for the whole list and tries once more. An ordered free on a held
`InOrderQueue` enters the queue's FIFO behind the held kernels instead of bypassing them directly to
the backend stream, so memory is never freed ahead of kernels that still read it. A SYCL context may
span multiple devices of one backend; `free(ptr, context)` and `get_pointer_type(ptr, context)`
query the backend (`cuPointerGetAttributes` on CUDA) to find the owning device context without
keeping a process-wide allocation table. Copies and 1-, 2- or 4-byte sets map directly to the
stream. Fills with any larger pattern size compile as a typed header template kernel in
`direct/memory_commands`, keeping `runtime` free of any dependency on `compiler` or `direct` and
generating native code for every target the consumer builds (including AMD targets that carry no PTX
fallback).

### Device images

`runtime/kernel_registry` keeps the images each binary registered, keyed by the binary's anchor
(COMPILATION). Multiple translation units in one binary that instantiate the same external-linkage
template kernel register idempotently under `(anchor, name)`, and unregistration removes only the
departing unit's records. Before resolving `(anchor, name, device)`, the registry empties the
release list (handling a dynamically reloaded binary that reuses an earlier virtual address), then
gives the context's `KernelLoader` a `KernelCode`: the symbol, the host's code when the program has
it, and the images that hold the kernel. The backend decides which form it runs, so the registry
knows no kind of backend. `host` takes the code in the program and reads no image. A GPU backend
derives its loader from `ModuleCache`, which goes through the images and asks for one kernel of one
image: the cubin whose architecture matches, else the PTX, which the driver compiles for a newer
GPU. Resolution serves both the launch path's
`KernelSlot` and `api/kernel_bundles`'s executable bundle lookup and `max_num_work_groups` occupancy
query (API, EXTENSIONS). A slot has room for 16 devices; a kernel on a device behind them is looked
up at each launch, which costs a lock and a search and leaves no array to free. Unregistering drops the
image's records and hands its modules to the release list (Solution). Registration and resolution
take the registry's lock, never across a backend call, and the launch path takes neither, since it
reads the inline slot.

### Devices and selection

At start the root loads the plugins and lists their devices. `SY_DEVICE_FILTER` (for example
`cuda:0,host`) limits what the program sees; CI sets it to `host`. An entry it cannot read is left out
with a line in the log, so a filter of such entries alone hides every device: a misspelt filter never
hands the program a device it did not name. `default_selector_v` prefers a GPU to the host device.

### Failures

Every unit returns a `Status` of `foundation/status`: `Ok`, `NoDevice`, `OutOfDeviceMemory`,
`OutOfHostMemory`, `HostTaskFailed`, `SelfWait`, `TopologyMismatch`, `Unsupported`,
`InvalidGroupSize`, `BackendFailure`, `KernelFault` and `DeviceLost`. The last two are device-fatal:
the driver's context of the device is broken, every queue of the device reports the failure from
then on, and no drain clears it. The rest are recoverable and belong to one queue.

`GroupLimits` of `runtime/backend_interface` holds how large the work-groups of a device may be. The
queue compares a launch with it before the launch is issued and answers `InvalidGroupSize`, so a
backend is given only groups that divide the range and fit.

A queue keeps the first failure of each run between two drains in a cell it writes once, atomically,
and never clears; a drain returns the failure and starts a new cell, into which a device-fatal one
is copied. Beside the failure the cell holds the sequence number of the command it touched, or none
when the failure showed only at a wait, and a mark reports a failure unless the cell names a command
behind the mark's point. The cell is written before `completed()` moves, so a thread that sees a
command as ended sees its failure. A queue skips the commands submitted once a failure is known,
except frees, mark records and the waits and signals of external semaphores, which another program
or API may be waiting for (EXTENSIONS, page EXTERNAL_RESOURCES). The commands it had already issued
run or fail on the device. A mark holds the cell of its run, so when a held queue resumes after a
failed mark, the runtime copies that failure into the dependent queue's cell before issuing its
queued commands, skipping dependent work instead of launching it on corrupt data. For an unheld
`after(mark)`, a failure already known fails the dependent queue at once. One found later is read
from the mark's cell at the dependent queue's own drain, without reading the other queue's state, so
along a chain of queues it moves one queue further at each drain. The direct interface returns the
failure from `finish()`; the SYCL surface turns it into an exception or an asynchronous error (API).

### Logging

The runtime logs through SushiLog under project `sushisycl`, one category per module, level from
`SY_LOG_LEVEL`. Plugin loads, device lists, refusals, fallbacks and failures are logged; no command
is.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/dynamic_library` | foundation | Loading a shared library, resolving a symbol and pinning the runtime's own library, one adapter per platform |
| `foundation/worker_pool` | foundation | A fixed set of threads that run tasks and chunked loops |
| `foundation/logging` | foundation | The SushiLog front: `K_SUSHISYCL_LOG_PROJECT` and the macros; each module declares its category |
| `foundation/status` | foundation | `Status`, the codes every layer returns, which of them are device-fatal, and `Result<T>` |
| `runtime/backend_interface` | runtime | The plugin interfaces and the entry point's ABI version |
| `runtime/plugin_loader` | runtime | Finding and loading the plugins |
| `runtime/kernel_slots` | runtime | `KernelSlot`, the record a binary keeps per kernel; installed, since the launch templates fill it |
| `runtime/kernel_registry` | runtime | Images by binary, and resolution through the context's loader |
| `runtime/submission` | runtime | Commands, the in-order queue, marks, failure tracking and the host-task FIFO |
| `runtime/usm` | runtime | Allocation and pointer queries through the context, `OrderedMemoryCapability`, the deferred frees and a queue's scratch memory |
| `runtime/buffers` | runtime | Buffer records, the region map, copies per memory and their release (page BUFFERS) |
| `runtime/recording_backend` | runtime | A context that runs nothing, writes down its calls and answers as a test says; only tests link it |
| `runtime/device_info` | runtime | The key and value types of device queries, and the keys of SYCL 2020's own queries |
| `runtime/device_selection` | runtime | The device filter and the default scoring |
| `runtime/runtime_root` | runtime | The process root that composes the rest |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The plugin interfaces, plugin loading, device discovery and selection | verified |
| 2 | The kernel registry: images per binary and kernel slots | built |
| 3 | The in-order queue, marks, failure tracking, USM and memory commands | verified |
| 4 | Host tasks: the hold, its FIFO and failures passed on through held marks | planned |
| 5 | Buffers: the region map, copies per memory, host access and release (page BUFFERS) | planned |

## Open questions

1. Should a backend sit on liboffload once it builds its CUDA plugin on Windows? It would cost a
   layer between the runtime and the driver on the launch path, measured before any move.
