# Runtime

**Status:** Shipped — 2026-12-24
**About:** The backend-neutral runtime: plugin interfaces, kernel registry, the in-order queue and its marks, USM, device selection and failure tracking
**Modules:** `modules/foundation/dynamic_library/`, `modules/foundation/worker_pool/`, `modules/foundation/logging/`, `modules/foundation/status/`, `modules/runtime/`

## Problem

The consumers submit many small commands, and they measure what each costs. sushiruntime's
`graph_runtimes` comparison runs five GPU workloads through its chain layer, which submits every
step as a kernel on an in-order SYCL queue, and through its replay layer, which launches a recorded
SYCL graph, and it sets both against raw CUDA, Taskflow and Kokkos on the RTX 3080 Ti
(`docs/reference/BENCHMARKS.md` of sushiruntime). Every microsecond between `parallel_for` and the
driver's launch call shows up in those rows.

The runtime also has to find devices behind more than one driver API, allocate unified shared memory
(USM), run commands in order or by their dependencies, run host tasks among device work, mark points
in a queue's order, report errors that happen after a call has returned, and accept device images
from binaries that load and unload while the program runs. The SYCL surface lets any thread call any
of it (API).

The consumers' hot paths narrow the problem. They allocate with USM, so there every dependency is
the queue's order or a mark the program names. A program that uses buffers names the data each
command touches, and the runtime has to work out the order and the transfers from that, without
costing the USM path anything.

## Solution

**Backends are plugins.** Each backend is a shared library that implements the interfaces of
`runtime/backend_interface`. The runtime loads every `sushisycl_backend_*` library found beside its
own; a plugin whose driver library is missing reports no device and logs one INFO line. A new
backend is a new library, and no runtime code changes.

**Ruling: a backend's object says whose it is.** The interfaces hand a backend its own objects back:
a stream gets a marker, and a capability a stream or a context. The backend needs its own class
again, and an object of another plugin read as that class would be read as other memory. The
interfaces first stated a precondition and trusted the caller. Now `Marker`, `Stream` and
`PeerAccessCapability` derive from `BackendObject`, whose `as_own<T>()` compares a key of the class
and returns `Status::ForeignObject` when it differs. The key is an address inside the plugin, so the
classes `cuda` and `hip` share have different ones. It costs one virtual call. `dynamic_cast` would
look the class up by its name, which is the same in both plugins. Decided on 2026-12-25 under the
owner's delegation.

**The runtime's queue is in order, has one caller at a time, and submits at once.**
`runtime/submission`'s `InOrderQueue` issues each command to its backend stream on the calling
thread before returning. The command refers to the kernel object in place, and nothing is allocated
on this path. Each kind of command is a type that gives itself to the stream and says whether it
still runs after a failure, so a new kind adds a type and edits no queue code. One thread at a time
calls a queue: the SYCL queue serialises its callers with its own lock (API).

**A queue behind a point the host has yet to reach keeps its commands.** Only `after(mark)` holds a
queue, and only when the mark is not issued: no stream has it yet, because a host task or a host
accessor comes before it. From then on a command joins the queue's list with a copy of its kernel
object, and the call returns. The thread that issues the mark goes through the list under its lock.
It puts the stream behind the mark, or fails the queue when the mark carries a failure, gives the
commands up to the next mark that is not issued, and clears the held flag when nothing is left. An
issue reads the flag with one acquire load. Clear, it issues to the stream; set, it takes the lock
of the list, reads the flag again under it, and joins the list if the flag is still set. Every call
to the stream is thus ordered after the one before, whichever thread makes it, and a command can
neither join a list nobody empties nor pass one that holds earlier commands. An allocation is given
at once, since the held commands know nothing of the memory. No command waits for a scheduler: USM
commands depend on nothing the runtime has to find, and a command with accessors has its
dependencies found on the submitting thread. The runtime has no out-of-order queue; the SYCL surface
builds one from in-order queues, marks and host tasks (API).

**A mark is recorded when it is asked for.** `mark()` records a backend marker after every command
issued so far and returns it with the queue's sequence number, and `after(mark)` makes the stream
wait for it. A stream waits only for markers of its own backend, so the calling thread waits for any
other mark, and also when the stream refuses. No command records a marker of its own. `InOrderQueue`
also keeps an atomic `completed()`, advanced on every drain and marker completion, so waits or
queries on already completed commands return without touching the stream. A mark taken while the
queue is held joins the held commands: it is recorded in its turn, and a queue told to run after it
holds its own commands until then. The markers of a timed queue keep the time: `elapsed_since` gives
the time between two of them, and `reached_at` a time on the steady clock of the host. The SYCL
surface builds its events on marks (API).

**A host task is work between marks, and the queue knows nothing of it.** `runtime/host_tasks` takes
work and the marks it runs behind, and returns the mark of its end, which is reached by the host and
belongs to no stream. A host task in an in-order queue runs behind the queue's own mark, and the
queue then runs `after` the end of the task. One of an out-of-order SYCL queue runs behind the marks
of its dependencies, and nothing waits for it that has not asked to (API). A task takes a thread
only once all of its marks are issued, so no thread waits for another host task. It then waits for
the device, runs the work, destroys it and reaches the end; the same thread gives the commands that
were held behind that end. Work behind a failure is destroyed without running.

A task that finds no idle thread gets a new one, up to four times the hardware threads, so tasks
that wait for one another run up to that count. The threads stay and start at the first host task.
The task may call any SYCL or driver function, which a driver callback such as `cuLaunchHostFunc`
forbids, with one exception: a wait for something behind its own end would wait for itself. A thread
that runs a task notes the end it owes. When it waits for a mark that is not issued, it walks back
through what holds that mark, and the wait returns `Status::SelfWait` if it meets the noted end. The
SYCL surface throws that as `errc::invalid`. The walk costs nothing outside a host task, where a set
of host tasks carried by every mark, the first design, would have cost each mark a merge. A cycle
through two tasks that wait for each other is not found.

**Buffers sit above the queue, never on the USM path.** A buffer knows which command last wrote and
read each of its regions, and names it by queue and ticket. Those names belong to the SYCL surface,
so the region map is in `api/shared_buffer` (API, page [BUFFERS](../API/BUFFERS.md)). It turns its
entries into marks, points of the host and copies, which this topic owns, and knows no more of the
runtime than that.

**What stays with SushiRuntime.** SushiSYCL runs commands in the order it is given: a queue's order,
a mark, or the order in which commands name a buffer. It neither splits a command, nor moves it to
another device, nor waits for a better time to run it. SushiRuntime, one layer up, decides what
runs, where and when. It keeps the task graph, the work-stealing scheduler, the partitioner, the
rebalancer and the residency of its data across devices. Two things could be taken for the same work
twice:

- *Buffers.* SushiRuntime allocates USM and tracks where its data lives itself, and none of its
  sources names a `sycl::buffer` today. A buffer's region map is for programs that call SYCL
  directly. Graph data put in buffers would be tracked twice, so it stays in USM.
- *Recorded graphs.* `runtime/graph` replays the nodes a program recorded, in the order it recorded
  them (GRAPH). Which steps are worth recording is SushiRuntime's decision.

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
  call that asks for a device, so a registration only records the source's anchor and its image
  under the registry's lock.
- The registry's lock is never held across a backend call or a library load. Resolution reads the
  image under the lock, loads the module without it and publishes the handle under it again, so an
  unregistration under the loader lock never waits for a thread that waits for the loader lock.
- Unregistering drops the binary's records and moves the modules loaded from its images to a
  release list, which the runtime empties at its next call made outside a loader lock. It waits for
  nothing, so a program drains every queue that ran the binary's kernels before it unloads the
  binary, as it would before unloading any code still in use.
- The root is never destroyed. When it is built, `foundation/dynamic_library` pins the runtime's own
  library until the process ends: `GetModuleHandleExW` with `GET_MODULE_HANDLE_EX_FLAG_PIN` on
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
  so a program can submit without receiving an event, because the event costs time on every command.
  SushiSYCL implements that extension (EXTENSIONS) and also records no marker for an event nobody
  uses. Unified Runtime itself was set aside as the backend layer: its adapters bring their own
  event and handle model, and SushiSYCL needs control of exactly that.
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
`unsupported`. Adding a query edits no existing module. `ask_flag` of `runtime/backend_interface`
answers the yes-or-no questions a backend is not asked: the three aspects that name a kind of
device, and the two about graphs, which run on every device (GRAPH).

The plugin entry point is `sushisycl_backend_entry(std::uint32_t abi_version, Backend** backend)`,
with C linkage. It returns the ABI version the plugin was built for and hands over a backend only
when that is the version it was given, so neither side touches an object of the other's version. The
runtime and its plugins come from the same build, and a plugin built for another ABI version is left
out with one line naming the plugin's path and both versions. A backend's object is gone before its
library is unloaded.

### The launch path

`launch(commands, shape, kernel)` over CUDA:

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
held launch copies the kernel object to the heap, since the call that gave it returns first.

### Marks

A mark is a counted share of a record, which names a point that is issued first and reached later. A
record of a stream has a backend marker, the sequence number it follows and the failure cell of its
run. A record of the host (`HostPoint`) has its owner instead of a marker, and is issued in the
moment it is reached. Whoever asks for a mark sees no difference between the two. Each queue pools
its own records, so a mark takes no lock another queue holds, and it records the marker that has
been free longest again once its point is reached. The pool also holds `completed()` and lives as
long as the queue or one of its marks, so a mark depends on the pool and never on the queue, and it
may outlive the queue. A queue has one owner and ends on that owner's thread once its commands have
ended. A queue told to run after another's mark remembers that run's cell and the sequence number,
never the mark. Waiting on a held mark waits for its issue, then for its marker. Draining a queue
synchronises the stream directly. The owner of a `HostPoint` is a host task or a host accessor (API,
page BUFFERS).

### USM and memory commands

Allocations go to the context's `Memory`, from the SYCL `malloc_*` functions and from the scratch
memory of a queue. `runtime/usm` declares `OrderedMemoryCapability`, which allocates and frees in a
stream's order; where a context lacks it, and for host and shared memory, `UsmHeap` frees later
instead, once a mark recorded at the free is reached. It checks its list of such frees before every
allocation and when the layer that drains a queue asks, since a queue does not know the heap. An
allocation that finds no memory waits for the whole list and tries once more. An ordered free on a
held `InOrderQueue` joins the held kernels instead of passing them, so memory is never freed ahead
of kernels that still read it. An allocation that finds no memory waits only for frees whose mark is
issued, since the others may wait for the very thread that asks. A SYCL context may span multiple
devices of one backend; `free(ptr, context)` and `get_pointer_type(ptr, context)` ask the `Memory`
of each of its device contexts, which knows the allocations it made, so no table spans the process.
Copies and 1-, 2- or 4-byte sets map directly to the stream. Fills with any larger pattern size
compile as a typed header template kernel in `direct/memory_commands`, keeping `runtime` free of any
dependency on `compiler` or `direct` and generating native code for every target the consumer builds
(including AMD targets that carry no PTX fallback).

### Device images

`runtime/kernel_registry` keeps the images each source registered, keyed by the source's anchor
(COMPILATION). The registration objects of a binary live and end with it, so unloading a binary
removes its own records only. Before resolving `(anchor, name, device)`, the registry empties the
release list (handling a dynamically reloaded binary that reuses an earlier virtual address), then
gives the context's `KernelLoader` a `KernelCode`: the symbol, the host's code when the program has
it, and the images that hold the kernel. The backend decides which form it runs, so the registry
knows no kind of backend. `host` takes the code in the program and reads no image. A GPU backend
derives its loader from `ModuleCache`, which goes through the images and asks for one kernel of one
image: the cubin whose architecture matches, else the PTX, which the driver compiles for a newer
GPU. Resolution serves the launch path and the executable bundles of `api/kernel_bundles` alike,
which reach a slot by the kernel's name (`KernelNames`, API). `KernelLoader::describe` tells how a
kernel runs on the device. A slot has room for 16
devices; a kernel on a device behind them is looked up at each launch, which costs a lock and a
search and leaves no array to free. Unregistering drops the image's records and hands its modules to
the release list (Solution). Registration and resolution take the registry's lock, never across a
backend call, and the launch path takes neither, since it reads the inline slot.

### Devices and selection

At start the root loads the plugins and lists their devices. `SY_DEVICE_FILTER` (for example
`cuda:0,host`) limits what the program sees, and a backend no entry names is not asked for its
devices, so its driver does not start. An entry it cannot read is left
out with a line in the log, so a filter of such entries alone hides every device: a misspelt filter
never hands the program a device it did not name. `default_selector_v` prefers a GPU to the host
device.

### Failures

Every unit returns a `Status` of `foundation/status`: `Ok`, `NoDevice`, `OutOfDeviceMemory`,
`OutOfHostMemory`, `HostTaskFailed`, `SelfWait`, `TopologyMismatch`, `GraphMisuse`, `ForeignObject`,
`Unsupported`, `InvalidGroupSize`, `WeakerProgress`, `BackendFailure`, `KernelFault` and
`DeviceLost`. The last two are device-fatal: the driver's context of the device is broken, every
queue of the device reports the failure from then on, and no drain clears it. The rest are
recoverable and belong to one queue.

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
along a chain of queues it moves one queue further at each drain. The SYCL surface turns a failure
into an exception or an asynchronous error (API).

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
| `runtime/plugin_loader` | runtime | Finding and loading the plugins, for the runtime and for `sushisycl++`; it tells its caller what became of each |
| `runtime/kernel_slots` | runtime | `KernelSlot`, the record a binary keeps per kernel; installed, since the launch templates fill it |
| `runtime/kernel_registry` | runtime | Images by source, and resolution through the context's loader |
| `runtime/submission` | runtime | Commands, the in-order queue and what it holds back, marks, points the host reaches, failure tracking |
| `runtime/host_tasks` | runtime | Work on threads of the host between marks |
| `runtime/usm` | runtime | Allocation and pointer queries through the context, `OrderedMemoryCapability`, the deferred frees and a queue's scratch memory |
| `runtime/recording_backend` | runtime | A context that runs nothing, writes down its calls and answers as a test says; only tests link it |
| `runtime/device_info` | runtime | The key and value types of device queries, and the keys of SYCL 2020's own queries |
| `runtime/device_selection` | runtime | The device filter and the default scoring |
| `runtime/runtime_root` | runtime | The process root that composes the rest |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The plugin interfaces, plugin loading, device discovery and selection | verified |
| 2 | The kernel registry: images per binary and kernel slots | verified |
| 3 | The in-order queue, marks, failure tracking, USM and memory commands | verified |
| 4 | Host tasks: held queues, points the host reaches, threads and failures passed on through held marks | verified |

## Open questions

1. Should a backend sit on liboffload once it builds its CUDA plugin on Windows? It would cost a
   layer between the runtime and the driver on the launch path, measured before any move.
