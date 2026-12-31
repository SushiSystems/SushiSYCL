# Backends

**Status:** Open — phases 3, 4 to be verified
**About:** The plugins that execute work: cuda over the CUDA Driver API, hip over HIP for AMD GPUs, level_zero over Level Zero for Intel GPUs, and host over a worker pool with fibers for work-group barriers
**Modules:** `modules/foundation/cpu_info/`, `modules/backend/`

## Problem

v0.1.0 runs work on two kinds of device. The RTX 3080 Ti (SM 8.6) runs the consumers' large tests
and their benchmarks. The CPU runs everything else: the CI runners on Linux and Windows have no GPU,
and the consumers' medium tests run there on a CPU device today, through the OpenCL CPU runtime
under intel-llvm.

Each device answers the queries the consumers make: name, vendor, driver version, global memory,
compute units, `host_unified_memory`, the aspects, `sub_group_sizes`, the architecture, the UUID,
the PCI address, free memory, the atomic and forward-progress capabilities. Each runs kernels,
copies, sets and fills in stream order, allocates the three kinds of USM, and keeps markers that the
runtime waits on and profiles with. Other users share the GPU in the same process: sushiruntime's
comparison runs raw CUDA beside SYCL, where memory one allocates may reach the other, and
sushiengine renders with Vulkan from memory a kernel has written.

## Solution

**`cuda`** is a plugin over the CUDA Driver API. It declares the driver types and functions it calls
in a header of its internal module, loads `nvcuda.dll` or `libcuda.so.1` at run time and resolves
every entry point through `cuGetProcAddress`. It builds with no file from NVIDIA and links no CUDA
library, and on a machine without the driver it reports no device. It works in each device's primary
context, the one the CUDA runtime uses, so memory and streams are shared with CUDA code in the same
process. A queue's stream is created non-blocking, so it never waits on the legacy default stream.

**`host`** is a plugin over the CPU. Its device is `info::device_type::cpu`. Each of its streams is
a FIFO of commands that the backend's worker pool runs in order. A range kernel is cut into
chunks, four per worker, and the workers take chunks from one atomic counter. An `nd_range` kernel
is cut into work-groups, taken the same way, each run on one worker (DEVICE_LIBRARY).
All three kinds of USM are ordinary aligned host memory.

Every plugin implements the interfaces of `runtime/backend_interface`. The capabilities of the
other topics are written with them: graphs with GRAPH, and cooperative launches, external memory
import, external semaphores and peer access with EXTENSIONS. The information that only an extension
asks for, such as the UUID, the PCI address, the architecture and the free memory, comes with that
extension's keys.

**`hip` and `level_zero`.** `hip` runs AMD GPUs over HIP's module interface, which mirrors the CUDA
Driver API, and `level_zero` runs Intel GPUs over Level Zero. Each declares the vendor calls it
makes in a header of its internal module and loads the vendor library at run time, as `cuda` does,
so neither builds against an SDK. COMPILATION's pages AMD_TOOLS and INTEL_TOOLS say which files each
needs on the user's machine.

**Ruling: the three GPU plugins share their streams, markers, memory and loader.** The checks of a
launch, the split of a strided copy, the host's clock, aligned allocations and the choice of an
image's code are the same on every vendor's GPU, and a second copy would drift. `backend/gpu_driver`
holds that logic once, over small interfaces whose functions are the driver calls the logic makes:
streams, events, memory and modules. `GpuDriver` holds one object of each for an open device.
`level_zero` implements them over command lists, one-shot events and kernels that carry their
arguments, and keeps those behind the interfaces. The small tests run each part over a driver that
records its calls, without a GPU. Decided on 2026-12-24 under the owner's delegation.

What only some drivers can do is an object of its own that `GpuDriver` holds, or null: ordered
memory, launches whose groups all run at once, imported memory, imported semaphores, access to a
peer, and graphs. A context offers the capability when the object is there. A device names itself to
its peers with a `PeerDevice`, the driver's number and context. A device asks the peer's own access
to peers for it, so a device of another backend is no peer. What a driver tells about one compiled kernel, its largest work-group, its
sub-group and its private memory, comes from `describe` of the module calls.

**Ruling: `cuda` and `hip` share their calls through `backend/cuda_interface`.** AMD copied CUDA's
driver function by function, down to the error numbers. Written twice, seven of the ten interfaces
differed in the names of the functions alone, so a fix in one could be forgotten in the other. The
module writes those seven once, as templates over a type that names what is the vendor's own: its
function table, its context, its device attributes and two constants. A template costs no call at
run time, and each plugin compiles its own copy, so a machine with one vendor loads nothing of the
other. Streams, modules and graphs share a base, from which each vendor derives the calls whose
structures differ. `level_zero` has another shape and stays outside. Decided on 2026-12-24 under the
owner's delegation.

**Ruling: the compiler compares each declared driver call with the vendor's header.** The plugins
declare the calls themselves, so a wrong parameter would only show at run time. Where the header is
installed, a test compares the arity, the size and the pointer parameters of every function, and the
layout of every structure. Without the header that test compiles to nothing.

**A plain range becomes groups in one place.** A GPU launches groups, so `backend/launch_groups`
turns the range of a `parallel_for` into `ceil(items / 256)` groups of one dimension, and the entry
point of the kernel leaves out the items past the end (COMPILATION). All three GPU plugins use it.
A range of up to 256 items is one group of its own size.

**Ruling: a plain range has two entry points, and the one for full ranges compares nothing.** Where
the range fills its groups, `launch` takes the kernel `FullRange<Name>`, whose work-items do not ask
whether they are past the end. On the RTX 3080 Ti a chain of 1,024 one-item kernels in one CUDA
graph took 844 ns a kernel without that comparison and 875 ns with it; a branch around it, which
asks for the number of groups, came to 855 ns at best (2026-12-30, driver 621.47, 40 rounds). The
price is a second copy of the machine code. SushiBLAS's `trsm.cpp` went from 149 kernels to 169, its
object grew by 3 percent, and it compiles in 40.7 s where it took 40.3. A shape whose size is always
one work-item, as a `single_task` has, keeps one entry point without the comparison.

**Ruling: the host prepares what a work-item needs to find its indices.** A work-item of a plain
range knows its number, and dividing it by the columns and the rows gives the indices. A GPU has no
instruction for a division, and one of 64 bits took about 20 more for each work-item. The shape
therefore carries a factor and two shifts per divisor (Granlund and Montgomery, [Division by invariant
integers using multiplication](https://dl.acm.org/doi/10.1145/178243.178249)), and a range of fewer
than 2^32 work-items divides with one multiplication. A larger range divides by the operator. A grid
of two or three dimensions was set aside: 257 columns would fill two groups with 255 work-items past
the end in each line, a range that fills its groups would be rare, and CUDA's 65,535 groups in the
slow dimensions would need this path beside it. The shape of an `nd_range` carries its group counts
for the same reason, and `get_group_range()` returns them.

**Ruling: 256 work-items a group.** Eight kernels ran twice on the RTX 3080 Ti on 2026-12-26 with
groups of 32 to 1,024 items: an axpy, a random gather and two exponentials over 2^24 items, a
stencil and a Mandelbrot set over 2^22, and two sparse products of 2^18 rows. Groups of 128 and of
256 take the same time within about 2 percent on all eight. Groups of 64 are 3 to 8 percent faster
on the sparse products and 6 to 10 percent slower on the stencil, the Mandelbrot set and the `float`
exponential. Groups of 1,024 are 13 to 35 percent slower on those three. No other GPU was measured.

## Literature review

- **CUDA Driver API** ([NVIDIA](https://docs.nvidia.com/cuda/cuda-driver-api/)). `cuGetProcAddress`
  returns the entry point of a requested version, which lets one plugin binary run on drivers newer
  than its headers. `cuFuncGetParamInfo` (CUDA 12.4) gives a kernel's parameter size, which the
  plugin compares with the size of the kernel object at each launch. `cuLaunchCooperativeKernel`
  gives the forward-progress guarantee a root-group barrier needs.
- **Unified memory on Windows.** The CUDA programming guide says a Windows process gets the basic
  unified memory model, with no concurrent access from host and device, on every GPU
  ([guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/)). The `cuda` device therefore
  reports shared allocations without concurrent access on Windows, and FIRST_RELEASE runs the
  consumers' shared-memory tests on Windows to check them against it.
- **DPC++'s CUDA adapter** in Unified Runtime and **AdaptiveCpp's CUDA backend** both map a SYCL
  queue to a CUDA stream and kernels to `cuLaunchKernel`. SushiSYCL follows the same mapping with
  one layer fewer between the queue and the driver. Both build against an installed CUDA toolkit;
  COMPILATION's page NVIDIA_TOOLS compares how each implementation obtains NVIDIA's files.
- **LLVM's offload runtime** builds its CUDA plugin against `dynamic_cuda`, a hand-written subset of
  `cuda.h`, when no toolkit is found, and opens `libcuda` at run time
  ([dynamic_cuda](https://llvm.googlesource.com/llvm-project/+/fd3907ccb583df99e9c19d2fe84e4e7c52d75de9/offload/plugins-nextgen/cuda/dynamic_cuda)).
  The `cuda` plugin declares the driver interface the same way, and tests its declarations against
  `cuda.h`.
- **Blender's `hipew`** declares the HIP interface itself. At run time it loads `amdhip64_7.dll` or
  `amdhip64_6.dll` on Windows and `libamdhip64.so.7` or `.so.6` on Linux, and reports an old driver
  when none loads
  ([hipew.c](https://github.com/blender/blender/blob/main/extern/hipew/src/hipew.c)). The `hip`
  plugin loads the same libraries the same way.
- **DPC++'s Unified Runtime** has a HIP and a Level Zero adapter beside its CUDA one, each mapping
  a SYCL queue to the vendor's stream or command list.
- **Scheduling a range on CPU threads.** A work-stealing deque (Chase and Lev, SPAA 2005) balances
  nested and uneven task trees. A SYCL range kernel is one flat loop of equal-cost items, so a
  shared counter over equal chunks balances it with one atomic add per chunk, and the host backend
  takes the counter.
- **AdaptiveCpp's OpenMP backend** and **PoCL** run work-groups on CPU threads; their barrier
  handling is in DEVICE_LIBRARY's review.

## Design

### cuda

| Concern | Mapping |
| --- | --- |
| Context | The device's primary context, retained by the plugin; before context-dependent calls, `cuCtxGetCurrent` checks the driver's real current context and switches with `cuCtxSetCurrent` only when different, so raw CUDA calls on the same thread never stale a cached pointer |
| Stream | `cuStreamCreate` with `CU_STREAM_NON_BLOCKING`, one per runtime queue; an out-of-order SYCL queue uses four (API) |
| Marker | A pooled `CUevent`, created with `CU_EVENT_DISABLE_TIMING` unless the queue is timed |
| Ordered memory | `OrderedMemoryCapability`: `cuMemAllocAsync` and `cuMemFreeAsync` on the queue's stream, offered when the device supports memory pools |
| Launch | `cuLaunchKernel`, the kernel object as its one parameter; a launch whose groups wait for each other is `cuLaunchCooperativeKernel` with the same parameter, and `cuOccupancyMaxActiveBlocksPerMultiprocessor` times the number of multiprocessors says how many groups that may have (EXTENSIONS) |
| Copy, set | `cuMemcpyAsync`; `cuMemcpy2DAsync` per slice of a strided copy, whose slice is one row where its rows lie side by side; rows further apart than 2 GiB are copied one by one; `cuMemsetD8Async`, `cuMemsetD16Async`, `cuMemsetD32Async` |
| Memory and semaphores shared with Vulkan | `cuImportExternalMemory`, `cuImportExternalSemaphore`, and a wait and a signal on the stream (EXTENSIONS, page EXTERNAL_RESOURCES) |
| USM | `cuMemAlloc`, `cuMemAllocManaged`, `cuMemHostAlloc` with `CU_MEMHOSTALLOC_PORTABLE`; the context's own `AllocationTable` answers what a pointer is, which costs no call of the driver and is the same for every GPU plugin |
| Prefetch, advice | Nothing: the queue takes the hint in its order and no plugin sees it |
| Modules | `cuModuleLoadDataEx` on a cubin of the device's major version whose minor version is not above the device's, else on the PTX, which the driver compiles and caches; `cuModuleGetFunction`; `cuModuleUnload` when an image is unregistered |
| Profiling | A timed marker before and after the command; `Marker::elapsed_since` calls `cuEventElapsedTime`; `Marker::reached_at`, behind SYCL `command_start`, adds the time since a reference event whose host time is known; a marker recorded more than 1 s after the last reference takes a new one, because the driver's 32-bit `float` of milliseconds is exact to 0.12 µs up to 2 s, and the API adds the elapsed time to the start to get `command_end`, so durations stay accurate across long sessions |

Device information:

| Query | Source |
| --- | --- |
| Name, global memory, compute units | `cuDeviceGetName`, `cuDeviceTotalMem`, `CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT` |
| Driver version | `cuDriverGetVersion` |
| Architecture | The compute capability: 8.6 is `nvidia_gpu_sm_86` |
| UUID, PCI address | `cuDeviceGetUuid`; the PCI domain, bus and device attributes |
| Free memory | `cuMemGetInfo` in the primary context |
| Local memory | `CU_DEVICE_ATTRIBUTE_MAX_SHARED_MEMORY_PER_BLOCK_OPTIN` less `CU_DEVICE_ATTRIBUTE_RESERVED_SHARED_MEMORY_PER_BLOCK`; `cuFuncSetAttribute` allows each kernel that much when it is found, since a launch otherwise gets 48 KB at most |
| Sub-group sizes | `{32}` |
| Aspects | `gpu`, `fp16`, `fp64`, `atomic64`, the three USM allocation aspects, `ext_oneapi_external_memory_import`; concurrent shared access only where the device attribute says so |

The declarations are in `driver_api.hpp` of the internal module `backend/cuda`. It holds only the
types, enumerators and functions the plugin calls, as driver API 12.0 states them, in the manner of
LLVM's `dynamic_cuda`. The plugin looks up `cuGetProcAddress_v2` by name and needs a driver of CUDA
12.0 or later; on an older one it reports no device and logs one line naming the driver's version. A
function added after 12.0 is called only where the driver has it: `cuFuncGetParamInfo` arrived in
12.4, and on an older driver the plugin skips the parameter-size check it serves. Where `cuda.h` is
installed, a test compiles the declarations beside it and asserts that every size, field offset and
enumerator value matches.

#### On Windows

The owner's card runs under WDDM, the display driver model, and three things differ from Linux:

- **Submission.** Under WDDM the driver may gather commands before it hands them to the GPU. Work
  the host waits for is always handed over by that wait. A semaphore signal that only Vulkan waits
  for has no such wait behind it. It reaches the GPU all the same (EXTENSIONS, page
  EXTERNAL_RESOURCES). If a driver ever holds one back, a `cuStreamQuery` after
  `cuSignalExternalSemaphoresAsync` pushes the stream out.
- **Time limit.** Windows resets a display GPU that does not answer within a limit, two seconds
  unless the machine sets another
  ([TDR](https://learn.microsoft.com/en-us/windows-hardware/drivers/display/tdr-registry-keys)).
  CUDA then returns `CUDA_ERROR_LAUNCH_TIMEOUT`, which the plugin maps to `Status::DeviceLost` with
  a log line that names the limit, so a long kernel is not mistaken for a bad pointer.
- **Shared allocations.** They have no concurrent access from host and device (Literature review),
  so the device reports `usm_shared_allocations` without the atomic and system aspects. While any
  kernel of the process runs, also in another queue, Windows denies the host every shared
  allocation: the program ends with the exception `0xC0000006`, whose cause is `0xC0000022`. A queue
  that ends does not wait for its kernels, so the program waits for them itself.

### hip and level_zero

| Concern | `hip` | `level_zero` |
| --- | --- | --- |
| Library | `amdhip64_7.dll` or `amdhip64_6.dll`; `libamdhip64.so.7` or `.so.6` | `ze_loader.dll`; `libze_loader.so.1` |
| Stream | `hipStreamCreateWithFlags` with `hipStreamNonBlocking`, one per runtime queue | An in-order immediate command list per runtime queue, which needs Level Zero 1.7 |
| Marker | A pooled `hipEvent_t`, created with `hipEventDisableTiming` unless the queue is timed; on Windows with a ticket before it (below) | A place that takes a new event from a pool at each record, since an event is signalled once; a timed one comes with `zeCommandListAppendWriteGlobalTimestamp` |
| Ordered memory | `hipMallocAsync` and `hipFreeAsync`, offered where the device supports memory pools | None; deferred frees (RUNTIME) |
| Launch | `hipModuleLaunchKernel`, the kernel object as its one parameter; HIP does not tell the size a kernel takes, so nothing is compared | `zeCommandListAppendLaunchKernel`, the kernel object as its first argument and dynamic local memory as its second; launches of one kernel take turns, since the kernel holds its arguments |
| USM | `hipMalloc`, `hipMallocManaged`, `hipHostMalloc` | `zeMemAllocDevice`, `zeMemAllocShared`, `zeMemAllocHost` |
| Modules | `hipModuleLoadData` on the code object of the device's architecture | `zeModuleCreate` on the SPIR-V module |
| Sub-group sizes | `{32}` on RDNA (CDNA wave64 deferred until hardware is available) | Device-reported (`{16, 32}` on Xe/Xe2), chosen by driver unless the kernel requests one |
| Aspects | As `cuda`, by the device's properties, with shared USM on every device (below) | `fp16`, `fp64` and `atomic64` only where the device's module properties name them |

The `hip` plugin needs HIP 6 or later, the versions those two library names carry. The owner's
AMD driver ships HIP 5.7 as `amdhip64.dll`, so phase 3 runs there after a driver update. HIP 7.16,
which ROCm 10.1.0 brings, does run on that GPU with the driver as it is (probed on 2026-12-30), and
the plugin does not find it: on Windows it looks for HIP in System32 alone, where AMD's driver puts it.
Each plugin
tests its declarations against the vendor's published headers, both open source, as `cuda` tests
its own against `cuda.h`.

**Ruling: on Windows a wait of HIP is believed only with a ticket.** When Windows resets a GPU, its
driver signals every fence, so HIP's waits return `hipSuccess` for commands that never ran. AMD
[changed the PAL wait](https://github.com/ROCm/rocm-systems/pull/13197) on 2026-11-11 to ask whether
the device still works; every release before it, 10.1.0 included, stays silent. The backend writes a
number behind the commands with `hipStreamWriteValue32` and compares it after the wait
(`modules/backend/hip/README.md`). Asking HIP's version instead was set aside, since a release branch
cut before the change can carry a later build number. A copy the driver gives to its own copy engine
is covered only as far as the engine and the ticket keep one order. The ticket is dropped once the
oldest HIP the plugin loads tells the reset itself. Decided on 2026-12-29 under the owner's
delegation; no reset was forced to see it work.

**Ruling: shared USM is offered on every AMD GPU.** `hipDeviceAttributeManagedMemory` is 0 on Windows
and on Linux without HMM, and there `hipMallocManaged`
[behaves as `hipMallocHost`](https://rocm.docs.amd.com/projects/HIP/en/latest/how-to/hip_runtime_api/memory_management/unified_memory.html).
Such memory keeps the promise of `usm_shared_allocations`: one address the host and the device both
read and write. A kernel on a card reads it over PCIe, which is slower than memory that moves, and a
program that needs the speed asks for device memory. The aspects for atomics and for system memory
follow the driver's attributes. Decided on 2026-12-29 under the owner's delegation.

### host

| Concern | Mapping |
| --- | --- |
| Device | One per process; name, instruction set, threads, memory and largest cache from `foundation/cpu_info`. Local memory lies in the machine's memory, and atomics take every order and scope |
| Stream | A FIFO of commands run in order by the worker pool; the submitter returns at once. The commands sit in two batches that take turns, so their memory is reused, and an empty FIFO holds no worker |
| Marker | A sequence number per stream, with a wait on the stream's condition. A stream that waits for another one's marker gives its worker back and is posted again when the marker is reached, so one worker is enough for any number of waiting streams |
| Range kernel | Chunks of the range, four per worker, claimed from one atomic counter; each chunk calls the kernel's host invoker over its items |
| `nd_range` kernel | Work-groups claimed from one atomic counter, one worker for each group, and a fiber for each work-item that waits; a cooperative (`use_root_sync`) launch gives each work-group a thread of a second pool, which starts at the first such launch, so groups that spin on an atomic never share a thread. The second pool is as large as the first, that is the most groups such a launch has, and one runs at a time |
| Copy, set | `std::memcpy`, row by row for a strided copy, and a fill of 1-, 2- or 4-byte elements, run in stream order (larger fills launch `FillKernel<T>` from `direct/memory_commands`) |
| USM | Aligned allocation for all three kinds, 64-byte aligned unless more is asked; a size above the `max_mem_alloc_size` the device reports is refused |
| Buffers | The host's copy, so a buffer over a host pointer runs in place without a transfer (API, page BUFFERS) |
| Profiling | The stream reads `std::chrono::steady_clock` when it reaches a timed marker |
| Sub-group sizes | `{32}`, as on the GPU, so a kernel tuned for warps behaves the same |
| Aspects | `cpu`, `fp16`, `fp64`, `atomic64`, the USM aspects, `host_unified_memory` |

**Ruling: four chunks per worker.** The count hardly matters on the consumers' kernels. Five benchmark
programs of sushiblas (element-wise, level 1, broadcast, sparse and rows by index) ran on the Ryzen 5
7600X with 1, 2, 4, 8, 16 and 32 chunks per worker, in four rounds, Release, 2026-12-31. Over their
96 rows of 0.03 to 230 ms the geometric mean of the times moves by 1.2% at most. Rows of 0.1 ms move
by more in both directions, and as far between two rounds with the same count. Four stays, since it
leaves idle workers something to take when one of them is held up.

The pool has one thread per hardware thread. The host invoker is a template instantiated in the
consumer's binary, so the compiler sees the kernel body inside the chunk loop and can vectorise it;
the backend reaches it through one function pointer per chunk, and for an `nd_range` kernel through
the worker's `WorkGroupRunner` (DEVICE_LIBRARY, The host work-group). Its loader takes that function
from the program and reads no device image (RUNTIME, Device images).

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/cpu_info` | foundation | The CPU's name, hardware threads and physical memory, one adapter per platform |
| `backend/allocation_table` | backend | The USM allocations of one context, found by any address inside them |
| `backend/launch_groups` | backend | The groups a launch runs in on a GPU |
| `backend/gpu_driver` | backend | `GpuDriver`, and the context, stream, marker, memory and loader over it that the GPU plugins share |
| `backend/cuda_interface` | backend | The driver calls CUDA and HIP both have, written once over what is a vendor's own |
| `backend/cuda` | backend | The CUDA plugin, built as `sushisycl_backend_cuda` |
| `backend/work_group_runner` | backend | One work-group on one thread: the turns of its work-items, barriers, exchanges and local memory |
| `backend/host` | backend | The host plugin, built as `sushisycl_backend_host` |
| `backend/hip` | backend | The HIP plugin for AMD GPUs, built as `sushisycl_backend_hip` |
| `backend/level_zero` | backend | The Level Zero plugin for Intel GPUs, built as `sushisycl_backend_level_zero` |

Each plugin is a shared library of its own, so the composition in `cmake/` gains a plugin target
beside the runtime library. A plugin depends on `runtime/backend_interface`, on the runtime modules
of the capabilities it implements and on foundation modules; `host` also depends on
`device/target_host` for the kernel's table and on `backend/work_group_runner`, which stands on
`foundation/fiber` and `device/target_host` and knows no stream. No plugin depends on another plugin
or on the SYCL interface.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The host plugin: streams, worker pool, range and nd_range kernels, USM | verified |
| 2 | The cuda plugin: primary context, streams, markers, launches, USM, modules and device information | verified |
| 3 | The hip plugin, run on the owner's integrated Radeon | built |
| 4 | The level_zero plugin, run on an Intel GPU | built |

## Open questions

1. Should a CUDA synchronisation spin or block? The primary context's scheduling flag is shared with
   every CUDA user in the process; sushiruntime's `run(1)` rows, which pay a round trip per step,
   measure the choice.
2. How many workers should the host backend keep when the program's own threads are busy? One per
   hardware thread is the start; the consumers' medium tests on a CI runner measure it.
3. Which Intel GPU runs the `level_zero` plugin's large tests? The owner's machine has none.
4. Does Intel's Windows driver install the Level Zero loader in System32, as AMD's driver installs
   HIP? The contents of Intel's driver installer answer it.
5. Does WSL2 over the RTX 3080 Ti support `libcuda.so.1` and Vulkan-to-CUDA `OPAQUE_FD` external
   memory import? NVIDIA's WSL guide leaves external memory undocumented and notes concurrent
   managed memory is unsupported; a `vulkaninfo` check and one `cuImportExternalMemory` probe
   inside WSL2 settle whether WSL2 can run Linux `large` tests (FIRST_RELEASE).
