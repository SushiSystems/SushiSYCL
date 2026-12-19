# Backends

**Status:** Open — phases 1, 2 to be verified
**About:** The plugins that execute work: cuda over the CUDA Driver API and host over a worker pool with fibers for work-group barriers
**Modules:** none

## Problem

v0.1.0 runs work on two kinds of device. The RTX 3080 Ti (SM 8.6) runs the consumers' large tests
and their benchmarks. The CPU runs everything else: the CI runners on Linux and Windows have no GPU,
and the consumers' medium tests run there on a CPU device today, through the OpenCL CPU runtime
under intel-llvm.

Each device answers the queries the consumers make: name, vendor, driver version, global memory,
compute units, `host_unified_memory`, the aspects, `sub_group_sizes`, the architecture, the UUID,
the PCI address, free memory, the atomic and forward-progress capabilities. Each runs kernels,
copies, sets and fills in stream order, allocates the three kinds of USM, and keeps markers that
the runtime waits on and profiles with. Two other users share the GPU in the same process:
sushiruntime's comparison runs raw CUDA beside SYCL, and memory one allocates may reach the other.

## Solution

**`cuda`** is a plugin over the CUDA Driver API. It loads `nvcuda.dll` or `libcuda.so.1` at run
time and resolves every entry point through `cuGetProcAddress` for the driver version it was built
against, so it links no CUDA library, and on a machine without the driver it reports no device.
It works in each device's primary context, the one the CUDA runtime uses, so memory and streams
are shared with CUDA code in the same process. A queue's stream is created non-blocking, so it
never waits on the legacy default stream.

**`host`** is a plugin over the CPU. Its device is `info::device_type::cpu`. Each of its streams is
a FIFO of commands that the backend's worker pool runs in order. A range kernel is cut into
chunks, four per worker to start with, and the workers take chunks from one atomic counter; phase 1
measures that count on the consumers' kernels. An `nd_range` kernel
is cut into work-groups, taken the same way, each run on one worker with fibers (DEVICE_LIBRARY).
All three kinds of USM are ordinary aligned host memory.

Both plugins implement every interface of `runtime/backend_interface` and the graph capability
(GRAPH). `cuda` also implements external memory import and peer access (EXTENSIONS).

## Literature review

- **CUDA Driver API** ([NVIDIA](https://docs.nvidia.com/cuda/cuda-driver-api/)). `cuGetProcAddress`
  returns the entry point of a requested version, which lets one plugin binary run on drivers newer
  than its headers. `cuFuncGetParamInfo` (CUDA 12.4) gives a kernel's parameter size, which the
  plugin checks against the kernel object once per kernel. `cuLaunchCooperativeKernel` gives the
  forward-progress guarantee a root-group barrier needs.
- **Unified memory on Windows.** The CUDA programming guide says a Windows process gets the basic
  unified memory model, with no concurrent access from host and device, on every GPU
  ([guide](https://docs.nvidia.com/cuda/cuda-c-programming-guide/)). The `cuda` device therefore
  reports shared allocations without concurrent access on Windows, and FIRST_RELEASE runs the
  consumers' shared-memory tests on Windows to check them against it.
- **DPC++'s CUDA adapter** in Unified Runtime and **AdaptiveCpp's CUDA backend** both map a SYCL
  queue to a CUDA stream and kernels to `cuLaunchKernel`. SushiSYCL follows the same mapping with
  one layer fewer between the queue and the driver.
- **Scheduling a range on CPU threads.** A work-stealing deque (Chase and Lev, SPAA 2005) balances
  nested and uneven task trees. A SYCL range kernel is one flat loop of equal-cost items, so a shared
  counter over equal chunks balances it with one atomic add per chunk, and the host backend takes
  the counter.
- **AdaptiveCpp's OpenMP backend** and **PoCL** run work-groups on CPU threads; their barrier
  handling is in DEVICE_LIBRARY's review.

## Design

### cuda

| Concern | Mapping |
| --- | --- |
| Context | The device's primary context, retained by the plugin; each calling thread makes it current once, cached in a thread-local |
| Stream | `cuStreamCreate` with `CU_STREAM_NON_BLOCKING`, one per runtime queue; an out-of-order SYCL queue uses four (API) |
| Marker | A pooled `CUevent`, created with `CU_EVENT_DISABLE_TIMING` unless the queue is timed |
| Ordered memory | `OrderedMemoryCapability`: `cuMemAllocAsync` and `cuMemFreeAsync` on the queue's stream, offered when the device supports memory pools |
| Launch | `cuLaunchKernel`, the kernel object as its one parameter; `cuLaunchCooperativeKernel` through the cooperative launch capability (EXTENSIONS) |
| Copy, set | `cuMemcpyAsync`, `cuMemsetD8Async`, `cuMemsetD16Async`, `cuMemsetD32Async` |
| USM | `cuMemAlloc`, `cuMemAllocManaged`, `cuMemHostAlloc` with `CU_MEMHOSTALLOC_PORTABLE`; `cuPointerGetAttributes` answers what a pointer is |
| Prefetch, advice | `cuMemPrefetchAsync`, `cuMemAdvise` |
| Modules | `cuModuleLoadDataEx` on the matching cubin, else on the PTX; `cuModuleGetFunction`; `cuModuleUnload` when an image is unregistered |
| Profiling | A timed marker before and after the command; times are taken relative to a reference marker recorded with a host clock reading when the context starts |

Device information:

| Query | Source |
| --- | --- |
| Name, global memory, compute units | `cuDeviceGetName`, `cuDeviceTotalMem`, `CU_DEVICE_ATTRIBUTE_MULTIPROCESSOR_COUNT` |
| Driver version | `cuDriverGetVersion` |
| Architecture | The compute capability: 8.6 is `nvidia_gpu_sm_86` |
| UUID, PCI address | `cuDeviceGetUuid_v2`; the PCI domain, bus and device attributes |
| Free memory | `cuMemGetInfo` in the primary context |
| Sub-group sizes | `{32}` |
| Aspects | `gpu`, `fp16`, `fp64`, `atomic64`, the three USM allocation aspects, `ext_oneapi_graph`, `ext_oneapi_external_memory_import`; concurrent shared access only where the device attribute says so |

The plugin is built when CMake finds the CUDA toolkit's `cuda.h`, and is left out with one
configure message when it does not. The toolkit as a dependency waits on the owner (B-5).

### host

| Concern | Mapping |
| --- | --- |
| Device | One per process; name, threads and memory from `foundation/cpu_info` |
| Stream | A FIFO of commands run in order by the worker pool; the submitter returns at once |
| Marker | A sequence number per stream, with a wait on the stream's condition |
| Range kernel | Chunks of the range, four per worker, claimed from one atomic counter; each chunk calls the kernel's host invoker over its items |
| `nd_range` kernel | Work-groups claimed from one atomic counter; one worker and one fiber per work-item for each group |
| Copy, set, fill | `std::memcpy`, `std::memset` and a loop, run in stream order |
| USM | Aligned allocation for all three kinds, 64-byte aligned unless more is asked |
| Profiling | `std::chrono::steady_clock` readings in nanoseconds |
| Sub-group sizes | `{32}`, as on the GPU, so a kernel tuned for warps behaves the same |
| Aspects | `cpu`, `fp16`, `fp64`, `atomic64`, the USM aspects, `host_unified_memory`, `ext_oneapi_graph` |

The pool has one thread per hardware thread. The host invoker is a template instantiated in the
consumer's binary, so the compiler sees the kernel body inside the chunk loop and can vectorise it;
the backend reaches it through one function pointer per chunk, and for an `nd_range` kernel hands it
the worker's `WorkGroupContext` (DEVICE_LIBRARY).

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/cpu_info` | foundation | The CPU's name, hardware threads and physical memory, one adapter per platform |
| `backend/cuda` | backend | The CUDA plugin, built as `sushisycl_backend_cuda` |
| `backend/host` | backend | The host plugin, built as `sushisycl_backend_host` |

Each plugin is a shared library of its own, so the composition in `cmake/` gains a plugin target
beside the runtime library. A plugin depends on `runtime/backend_interface`, on the runtime
modules of the capabilities it implements and on foundation modules; `host` also depends on
`device/target_host` for the work-group context. No plugin depends on another plugin or on the SYCL
interface.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The host plugin: streams, worker pool, range and nd_range kernels, USM | planned |
| 2 | The cuda plugin: primary context, streams, markers, launches, USM, modules and device information | planned |

## Open questions

1. Should a CUDA synchronisation spin or block? The primary context's scheduling flag is shared with
   every CUDA user in the process; sushiruntime's `run(1)` rows, which pay a round trip per step,
   measure the choice.
2. Can CI build the `cuda` plugin without the CUDA toolkit? It needs only `cuda.h` at build time.
   Installing the toolkit on a runner is one route; its download size and licence are the owner's
   call.
3. How many workers should the host backend keep when the program's own threads are busy? One per
   hardware thread is the start; the consumers' medium tests on a CI runner measure it.
