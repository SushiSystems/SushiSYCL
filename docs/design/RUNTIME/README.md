# Runtime

**Status:** Open — phases 1-4 to be verified
**About:** The backend-neutral runtime: plugin interfaces, kernel registry, the in-order queue and its marks, USM, device selection and failure tracking
**Modules:** none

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

The consumers narrow the problem. They allocate with USM only and never create a buffer or an
accessor other than `local_accessor`, so no command depends on another through the data it
touches; every dependency is the queue's order or a mark the program names.

## Solution

**Backends are plugins.** Each backend is a shared library that implements the interfaces of
`runtime/backend_interface`. The runtime loads every `sushisycl_backend_*` library found beside its
own; a plugin whose driver library is missing reports no device and logs one INFO line. A new
backend is a new library, and no runtime code changes.

**The runtime's queue is in order, has one caller at a time, and submits at once.**
`runtime/submission`'s `InOrderQueue` issues each command to its backend stream on the calling
thread before returning. The command refers to the kernel object in place, and nothing is allocated
on this path. One thread at a time calls a queue: the direct interface's `Queue` has one owner, and
the SYCL queue serialises its callers with its own lock (API).

**A held queue hands off under its FIFO's lock.** Only the caller sets a queue's held flag, when it
submits a host task or runs after a held mark. A thread that releases the hold, the host-task thread
of this queue or of the queue whose mark it waited for, drains the FIFO under the FIFO's lock,
issues the commands, and clears the flag under the same lock. An issue reads the flag with one
acquire load. Clear, it issues to the stream; set, it takes the FIFO's lock, reads the flag again
under it, and joins the FIFO if the flag is still set. Every call to the stream is thus ordered
after the one before, whichever thread makes it, and a command can neither join a FIFO nobody
drains nor pass one that holds earlier commands. With
USM only, no command waits for the runtime to work out a dependency, so the device path needs no
scheduler thread. The runtime has no out-of-order queue; the SYCL surface builds one from in-order
queues and marks (API).

**A mark is recorded when it is asked for.** `mark()` records a backend marker after every command
issued so far and returns it with the queue's sequence number, and `after(mark)` makes the stream
wait for it. No command records a marker of its own. A mark taken while the queue is held behind a
host task cannot be recorded yet: it is recorded when the held commands are issued, and a queue
told to run after it holds its own commands until then. A timed queue records a marker with timing
at every mark. The SYCL surface builds its events on marks (API).

**A host task runs on a host-task thread, and the queue holds what follows it.** The runtime root
owns a pool of host-task threads, one per hardware thread. On an in-order queue, the commands
submitted after a host task wait in the queue's FIFO, and the thread that ran the task issues them
once it returns. Marks taken behind the task are valid at once and are recorded when the held
commands are issued. The task may call any SYCL or driver function, which a driver callback such as
`cuLaunchHostFunc` forbids, with one exception: a wait on its own queue, or on a mark held behind
it, would wait for itself. A hold records the host task it waits for and carries it through every
mark it passes on, so the runtime also catches a wait on another queue that is held behind the
calling task through a chain of marks. It refuses each such wait with `Status::SelfWait`, which the
SYCL surface throws as `errc::invalid` and the direct interface treats as a broken precondition. A
host task that blocks in any other SushiSYCL wait lends its thread: the pool starts one more thread
for as long as it blocks, so tasks that wait on other tasks cannot use the pool up.

**Ruling: one runtime object per process.** `sycl::device::get_devices()` and `sycl::queue{}` take
no argument that could carry a runtime, so the SYCL interface needs a root it reaches without one.
`runtime/runtime_root` builds the `Runtime` on first use and destroys it at exit; it is the only
global. Everything under it takes its dependencies through constructors, so a test builds its own
`Runtime` over a fake backend. The doctrine forbids a singleton, so this ruling waits on the owner
(B-3).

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
  level_zero and host plugins, so it cannot reach the owner's GPU; Open question 3.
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
| `Backend` | Names the backend and enumerates its platforms and devices |
| `Device` | Answers the info queries and aspects of one device, by the keys of `runtime/device_info` |
| `Context` | Creates the device's streams, markers and module cache, and outlives them |
| `Stream` | One in-order lane: launch, copy, fill, set, wait for a marker, record a marker, synchronise |
| `Marker` | A point in a stream: query, wait, elapsed time when timed |
| `Memory` | Allocate and free device, shared and host USM; answer what a pointer is |
| `ModuleCache` | Load an image payload for the device and return a kernel handle by name; release an image |

`Stream` is one role: every user of a lane enqueues to it and waits for its end. A feature only
some backends have is a capability interface, asked for by type:
`context.capability<GraphCapability>()` returns a pointer or null. Graphs, external memory, peer
access, cooperative launch and ordered memory are capabilities, each declared in the runtime module of its feature,
so a backend implements the ones it supports and the interfaces stay narrow.

A device query is a typed key of `runtime/device_info`. That module holds the key and value types
and the keys of SYCL 2020's own queries; a module that adds queries, such as an extension, declares
its keys in a runtime module of its own, and a device answers a key it does not know with
`unsupported`. Adding a query edits no existing module.

The plugin entry point is `extern "C" sushisycl_backend_entry(std::uint32_t abi_version)`. The
runtime and its plugins come from the same build, and a plugin built for another ABI version is
refused with one line naming the plugin, both versions and its path.

### The launch path

`launch(queue, range.in_groups<256>(), kernel)` on a direct queue over CUDA:

1. `launch` records a `Command` on the stack: the kernel's slot, a pointer to the launch argument
   and its size, the ranges, the group size, the dynamic local memory, and the capability that
   performs the launch when an option names one (API, page DIRECT).
2. `InOrderQueue::issue` reads the held flag, gives the command its sequence number and calls
   `Stream::launch`.
3. The CUDA stream reads the slot's handle (one atomic load after the first launch) and calls
   `cuLaunchKernel` with the kernel object as the single by-value parameter.

The path allocates nothing and takes no lock. It makes two virtual calls and compares the calling
thread's current CUDA context with the queue's (BACKENDS). `sycl::queue::parallel_for` adds the
SYCL queue's lock and the event value with one more reference on the queue (API). None of it is
measured yet: API phase 7 measures both paths against a bare `cuLaunchKernel` loop on the same
stream. A command that has to outlive the call
(held behind a host task, or recorded into a graph) copies the kernel object into the queue's arena
of fixed blocks, which it reuses.

### Marks

A command is held (in a FIFO, not issued), issued or complete, and the queue tells which from its
sequence number. A mark holds a backend marker from the context's pool, with an intrusive count, and
the sequence number it follows; a released marker returns to the pool. Waiting on a held mark waits
for its issue, then for its marker. Draining a queue synchronises the stream directly.

### USM and memory commands

Allocations go to the context's `Memory`, from the SYCL `malloc_*` functions and from the direct
arrays. `runtime/usm` declares `OrderedMemoryCapability`, which allocates and frees in a stream's
order; where a context lacks it, the runtime frees later instead, once a mark recorded at the free
is reached, checking its list of such frees at every drain and before every allocation. A context belongs to
one backend, so `free(ptr, context)` and `get_pointer_type(ptr, context)` need no table of every
allocation. Copies and sets map to the stream. A fill whose pattern is 1, 2 or 4 bytes uses the
driver's set operations; other sizes launch a fill kernel from the runtime's own device image,
built by the in-tree driver.

### Device images

`runtime/kernel_registry` keeps the images each binary registered, keyed by the binary's anchor
(COMPILATION). Resolving (anchor, name, device) loads the image's payload for the device through its
`ModuleCache`: the cubin whose architecture matches, else the PTX, which the driver compiles for a
newer GPU. Unregistering synchronises every stream of the contexts that loaded the image, since
the binary's code is about to leave the process, and then releases its modules. Registration and resolution
take a lock, and the launch path takes neither, since it reads the slot.

### Devices and selection

At start the root loads the plugins and lists their devices. `SY_DEVICE_FILTER` (for example
`cuda:0,host`) limits what the program sees; CI sets it to `host`. `default_selector_v` prefers a
GPU to the host device.

### Failures

Every unit returns a `Status` of `foundation/status`: `Ok`, `NoDevice`, `OutOfDeviceMemory`,
`OutOfHostMemory`, `HostTaskFailed`, `SelfWait`, `TopologyMismatch`, `Unsupported`,
`BackendFailure`, `KernelFault` and `DeviceLost`. The last two are device-fatal: the driver's
context of the device is broken, every queue of the device reports the failure from then on, and
no drain clears it. The rest are recoverable and belong to one queue.

A queue keeps the first failure of each run between two drains in a cell it writes once,
atomically, and never clears; a drain returns the failure and starts a new cell. It skips the
commands submitted once a failure is known, except frees and mark records, and the commands it
had already issued run or fail on the device. A mark holds the cell of its run, so a queue that ran
after the mark reports the other queue's failure at its own drain, without reading the other
queue's state. The direct interface returns the failure from `finish()`; the SYCL surface turns it
into an exception or an asynchronous error (API).

### Logging

The runtime logs through SushiLog under project `SY`, one category per module, level from
`SY_LOG_LEVEL`. Plugin loads, device lists, refusals, fallbacks and failures are logged; no command
is.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/dynamic_library` | foundation | Loading a shared library and resolving a symbol, one adapter per platform |
| `foundation/worker_pool` | foundation | A fixed set of threads that run tasks and chunked loops |
| `foundation/logging` | foundation | The SushiLog front: `K_SY_LOG_PROJECT`, the macros, one category per module |
| `foundation/status` | foundation | `Status`, the codes every layer returns, and which of them are device-fatal |
| `runtime/backend_interface` | runtime | The plugin interfaces and the entry point's ABI version |
| `runtime/plugin_loader` | runtime | Finding and loading the plugins |
| `runtime/kernel_registry` | runtime | Images by binary, kernel slots, resolution |
| `runtime/submission` | runtime | Commands, the in-order queue, marks, failure tracking and the host-task FIFO |
| `runtime/usm` | runtime | Allocation and pointer queries through the context, `OrderedMemoryCapability` and the deferred frees |
| `runtime/device_info` | runtime | The key and value types of device queries, and the keys of SYCL 2020's own queries |
| `runtime/device_selection` | runtime | The device filter and the default scoring |
| `runtime/runtime_root` | runtime | The process root that composes the rest |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The plugin interfaces, plugin loading, device discovery and selection | planned |
| 2 | The kernel registry: images per binary and kernel slots | planned |
| 3 | The in-order queue, marks, USM and memory commands | planned |
| 4 | Host tasks and failure tracking | planned |

## Open questions

1. Should a backend sit on liboffload once it builds its CUDA plugin on Windows? It would cost a
   layer between the runtime and the driver on the launch path, measured before any move.
