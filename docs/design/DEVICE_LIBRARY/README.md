# Device library

**Status:** Open — phases 1-6 to be verified
**About:** The code a kernel runs: work-item queries, barriers, sub-groups, atomics, math, half and matrix fragments, written once per device target
**Modules:** `modules/device/`

## Problem

A kernel body calls `item.get_global_id(0)`, `group_barrier(g)`, `permute_group_by_xor(sg, x, 1)`,
`atomic_ref<...>::fetch_add`, `sycl::exp` on `half`, and `joint_matrix_mad`. Each call has to
become the right code on every target. On an NVIDIA GPU that means a special register read, a
`bar.sync`, a `shfl.sync`, an `atom.*`, a libdevice call or an `mma` instruction. On the CPU it
means code that runs one work-item among the others of its group on a single thread, waits for
the rest of the group at a barrier, and exchanges values with the other 31 members of its
sub-group.

sushiblas sets the demand. Its kernels use `nd_range` with `local_accessor` and
`group_local_memory_for_overwrite`, `group_barrier`, sub-group shifts, permutes, `reduce_over_group`
and `any_of_group`, `atomic_ref<uint32_t>` with relaxed and acq_rel orders at device scope,
`atomic_fence`, about forty math builtins, `half` throughout, `vec`, `bit_cast`,
`address_space_cast`, and `joint_matrix` for half by half into float with K of 16 on NVIDIA GPUs.
Some of its kernels carry inline PTX (`ldmatrix`, `mma.sync.m16n8k16`, `cp.async`) behind
`__SYCL_CUDA_ARCH__ >= 800`. The consumers' tests in CI run every kernel on a CPU device, so the
host target has to run all of this correctly, barriers and sub-groups included.

## Solution

Each target is one header-only module that supplies the same set of primitives, a struct of static
functions that meets the contract `TargetIntrinsics`: work-item and group ids and ranges, the
work-group barrier, the sub-group barrier and shuffles, atomics by order and scope, fences, the base
of local memory, the math primitives and the matrix fragment operations. The SYCL kernel-side types
(`nd_item`, `group`, `sub_group`, `atomic_ref`, the group algorithms, the math builtins) are written
once, over `CurrentTarget`. The driver chooses the target by defining `__SUSHISYCL_TARGET_HEADER__`
for each device pass, and one computed `#include` pulls it in, so a new target adds a module and a
driver row and leaves every SYCL type as it is. Without the macro, in the host pass and in a source
compiled without `-fsycl`, the include names the host target's header.

**NVPTX.** Ids and ranges read the PTX special registers through clang's `__nvvm_read_ptx_sreg_*`
builtins. The work-group barrier is `__nvvm_bar_sync`, shuffles are `__nvvm_shfl_sync_*` with a
full mask, atomics and fences are clang's `__scoped_atomic_*` builtins, math calls libdevice's
`__nv_*` functions, which the driver links into the device pass. Matrix fragments use clang's
`__hmma_m16n16k16_*` builtins, the ones its CUDA `mma.h` uses. The sub-group is the warp: size 32.
`use_root_sync` launches cooperatively for concurrent work-group residency (BACKENDS); no consumer
calls `group_barrier(root_group)`, so grid-wide barrier lowering waits until after v0.1.0.

**Host.** A range kernel cannot hold a barrier, so the host target runs it as a plain loop over a
chunk of the range, which the compiler is free to vectorise. An `nd_range` work-group runs on one
worker thread with one fiber per work-item: `group_barrier` switches to the next fiber, and the
group passes the barrier when its last work-item arrives. A sub-group is up to 32 consecutive
work-items; when `local_range` is not a multiple of 32, the last sub-group holds `local_size % 32`
active work-items (`get_local_range()` returns that active count, `get_max_local_range()` returns
32), and its barrier and collectives wait only for those active fibers. A cooperative
(`use_root_sync`) launch runs each work-group on its own dedicated OS worker thread to completion
(BACKENDS) instead of multiplexing groups on fibers: `sushiblas`'s `ticketed_launch.hpp` spins on
atomic tickets across co-resident work-groups, and a fiber spinning in an atomic loop would never
yield to another group sharing its thread. Atomics are clang's `__atomic_*` builtins with the same
orders, since `std::atomic_ref` arrived in C++20 and the headers start at C++17, and scope has no
effect on the host because all of its memory is one address space. Math calls `<cmath>` (converting
`half` through `float`, because MSVC STL `<cmath>` provides no `_Float16` overloads).

**Ruling: on the host, `nd_range` kernels run on fibers in v0.1.0.** Range kernels run as plain
loops. An `nd_range` kernel pays a fiber switch per work-item per barrier, and a sub-group
collective pays one for each of the sub-group's 32 work-items. Meyer et al. measured library fibers
up to orders of magnitude behind compiler-based barrier lowering. Whether the consumers' medium
tests stay inside their budgets at that cost is measured in phase 2 (Open question 4);
compiler-based lowering for the host is phase 4.

**Local memory.** A `local_accessor` holds an offset into the work-group's dynamic local memory. The
specification constructs it with the command's handler, which aligns the next offset to
`alignof(T)`, hands it to the accessor, and adds the aligned byte size to the command's total. The
launch passes that total as the dynamic shared memory size on NVPTX, or as the size of a per-worker
buffer on the host. Static local memory is the contract primitive `static_local<Size, Align>()`,
returning a pointer to `Size` bytes aligned to `Align`, so no constructor runs in `.shared` memory.
Every call returns memory of its own, in every language mode:

- On NVPTX it calls the front end's `__sycl_allocateLocalMemory` (COMPILATION, Solution) and is
  always inlined, as is every function that wraps it. A probe in C++17 and C++26 gave two calls for
  one type, and two calls through one helper, a `.shared` array each. A call in a loop keeps one
  array, or one per copy when the optimiser unrolls the loop.
- On the host, the n-th call a work-item makes returns the n-th slot of its group. Every work-item
  of a group reaches these calls in the same order, since they are group functions, so all of them
  get one slot. The slots come from the worker's local memory arena, which grows by blocks and
  serves the next group again.

A template tag of the form `auto Tag = []{}` was set aside: C++17 has no closure in a template
argument, and the front end rejects it there. `group_local_memory<T>(g, args...)` requires
`std::is_trivially_destructible_v<T>`, constructs `T` with placement `new` on work-item 0 and
synchronises the work-group; `group_local_memory_for_overwrite` skips construction. Both and the
direct interface's `local_memory` (API) are built on this primitive.

**AMD and Intel, after v0.1.0.** `device/target_amdgcn` reads ids through clang's
`__builtin_amdgcn_workitem_id_*` and `__builtin_amdgcn_workgroup_id_*`, waits with
`__builtin_amdgcn_s_barrier`, shuffles with `__builtin_amdgcn_ds_bpermute`, takes atomics from the
`__scoped_atomic_*` builtins as NVPTX does, calls the device libraries' `__ocml_*` functions for
math, and runs wave32 on RDNA (COMPILATION, page AMD_TOOLS). `device/target_spirv` calls the
`__spirv_*` built-in functions that the translator turns into SPIR-V instructions, and its math
becomes OpenCL.std instructions through `__spirv_ocl_*`, so it links no library; sub-group width is
chosen by Intel's compiler unless the kernel requests `sub_group_size<N>` (COMPILATION, page
INTEL_TOOLS). Both keep static local memory in address space 3 and list no matrix combination in
their first phase.

**`half`** wraps `_Float16` on both device and host. On NVPTX it compiles to native FP16
instructions; on x86-64 without FP16 ISA clang lowers `_Float16` arithmetic through `float`,
`device/target_host` converts math builtins through `float` for `<cmath>`, and `api/vector_types`
specialises `std::numeric_limits<sycl::half>`. Phase 1 verifies that Windows clang links `_Float16`
conversion helpers with no unresolved symbol.

**`joint_matrix` on the host.** The types and functions compile in the host pass, so a source that
holds a matrix kernel still builds with `host` among its targets. The host device lists no matrix
combination, and a matrix operation reached on it stops the program with one line naming the
kernel. sushiblas chooses its matrix path from the device's architecture, which on the host device
is `x86_64`, so the host device never reaches it; FIRST_RELEASE checks that with sushiblas's tests.

## Literature review

- **PTX ISA** ([NVIDIA](https://docs.nvidia.com/cuda/parallel-thread-execution/)) and the
  [libdevice guide](https://docs.nvidia.com/cuda/libdevice-users-guide/) define the instructions
  and the math library the NVPTX target emits. The probe confirmed clang lowers its builtins to
  them.
- **Fibers and their cost.** hipSYCL first ran `nd_range` kernels on CPUs on Boost.Fiber, then
  replaced it with a compiler transformation in its host pass ([hipSYCL
  0.9.2](https://adaptivecpp.github.io/hipsycl/release/cpu/extension/nvc++/hipsycl-0.9.2)). Meyer,
  Alpay, Hack, Fröning and Heuveline ("Implementation Techniques for SPMD Kernels on CPUs", IWOCL
  2023, [doi:10.1145/3585341.3585342](https://doi.org/10.1145/3585341.3585342)) compare library
  fibers, PoCL's deep loop fission and continuation-based synchronisation (CBS). They report CBS
  ahead of fibers by up to orders of magnitude, show a class of kernels that deep loop fission
  miscompiles, and recommend CBS. SushiSYCL takes fibers for v0.1.0 because they need no compiler
  pass. CBS needs an LLVM pass in the host pass, which on Windows means a plugin that LLVM loads
  only from builds exporting their symbols for it, so it waits for phase 4 (Open question 1).
- **PoCL** (Jääskeläinen et al., "pocl: A Performance-Portable OpenCL Implementation", IJPP 2015)
  forms work-group functions by loop fission at barriers; the reference for the later phase, with
  the flaw Meyer et al. found.
- **DPC++'s matrix extension**
  ([sycl_ext_oneapi_matrix](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_matrix/sycl_ext_oneapi_matrix.asciidoc))
  maps `joint_matrix` on NVIDIA GPUs to the WMMA builtins. SushiSYCL follows the same mapping for
  the combination sushiblas uses.
- **Windows fibers**
  ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/procthread/fibers)) switch in user
  mode with no system call. On Linux, `swapcontext` executes a `rt_sigprocmask` system call on every
  switch; `fiber_linux.cpp` uses a System V ABI callee-saved register switch in assembly, as
  Boost.Context does, switching purely in user mode with zero system calls.

## Design

### The target contract

`device/target_contract` declares what `TargetIntrinsics` asks of a target, as the C++17 trait
`is_target_intrinsics_v<T>` (API, Solution). Its groups:

| Group | Primitives |
| --- | --- |
| Constants | `K_MAX_KERNEL_PARAM_BYTES`, `K_DEFAULT_SUB_GROUP_SIZE` (0 when driver-chosen, 32 on NVPTX/RDNA/host) |
| Index space | `local_id(d)`, `local_range(d)`, `group_id(d)`, `group_range(d)`, `sub_group_local_id()`, `sub_group_id()`, `sub_group_range()` |
| Synchronisation | `work_group_barrier(scope)`, `sub_group_barrier()`, `fence(order, scope)` |
| Sub-group exchange | `shuffle(x, lane)`, `shuffle_xor(x, mask)`, `shuffle_down(x, delta)`, `shuffle_up(x, delta)`, `ballot(p)` for 32-bit and 64-bit words |
| Atomics | `load`, `store`, `exchange`, `compare_exchange`, `fetch_add`, `fetch_min`, `fetch_max`, `fetch_and`, `fetch_or`, `fetch_xor`, each by order, scope and address space |
| Local memory | `dynamic_local_base()`, `static_local<Size, Align>()` |
| Math | the scalar primitives the builtins expand from, for `float`, `double` and `half` |
| Matrix | load, store, fill and multiply-add of the fragments of each supported combination |

Every target module ends with `static_assert(is_target_intrinsics_v<ThisTarget>)`, and a compile
test per target holds it there. The SYCL types never name a target; they name `CurrentTarget`.

### Kernel-side types over the contract

`device/device_math` expands each SYCL math builtin over scalars, `vec` and `marray` from the
contract's scalar primitives, so the overload sets exist once. The group algorithms are written
over the sub-group exchange and the barrier: a work-group reduction reduces inside each sub-group by
shuffles, writes one value per sub-group to local memory, passes a barrier and reduces those values
in the first sub-group. The same code runs on NVPTX and on the host, where the shuffles go through
the exchange buffer.

### The host range loop

The host pass gives each kernel type a `HostKernel` of `device/target_host`, a table of the functions
that run it, and the table's address is the kernel's handle on the host device. `run_range` takes the
kernel object and a `RangeChunk`, consecutive items of the range, and calls the kernel's body for
each. The items of a chunk are walked row by row, so the inner loop runs over the last dimension alone
and the compiler can vectorise it. A range kernel has no barrier and takes no fiber.

### The host work-group

The host backend calls the host invoker of an `nd_range` kernel once per work-group, on one of its
workers, and passes it that worker's `WorkGroupContext`, a type of `device/target_host` that holds
the fiber cache, the local memory arena and the 32-slot exchange buffers. The invoker takes
`local_range` fibers from the cache, starts one per work-item, and runs them in turn; a fiber gives
up the thread at a barrier or at its end. The cache keeps fibers between groups, so the steady state
creates none. The backend depends on `device/target_host` for the context type, and the invoker
never names the backend.

A fiber's stack reserves 256 KiB and commits pages as it grows. On Linux, each worker reserves one
contiguous virtual slab for its fiber pool (one `mmap` per worker) instead of one `mmap` plus
guard page per fiber, because 1,024 separate guarded mappings per worker on a 32- or 64-thread
machine exceed Linux's default `vm.max_map_count` of 65,530 and fail with `ENOMEM`; per-fiber guard
pages are enabled only in debug stack-probe builds with a bounded fiber cache. Twelve workers
reserve 3 GiB of virtual address space, and the physical memory committed is a few pages per
work-item.

`foundation/fiber` owns the context: create, switch and delete, with `fiber_windows.cpp` on
`CreateFiberEx` and `SwitchToFiber` and `fiber_linux.cpp` on a zero-syscall System V assembly
register switch for x86-64 and AArch64. Because CI builds and tests under both AddressSanitizer and
ThreadSanitizer, `foundation/fiber` notifies the sanitisers across every switch using
`__sanitizer_start_switch_fiber` / `__sanitizer_finish_fiber_switch` under ASan and
`__tsan_create_fiber`, `__tsan_switch_to_fiber` and `__tsan_destroy_fiber` under TSan (guarded by
the compiler's sanitiser feature checks). No other module holds a platform check.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/fiber` | foundation | User-mode execution contexts, one adapter per platform |
| `device/target_contract` | device | The contract `TargetIntrinsics`, its trait, and the computed include of the current target |
| `device/target_nvptx` | device | The NVPTX primitives |
| `device/target_host` | device | The host primitives over fibers, the range loop and `HostKernel` |
| `device/target_amdgcn` | device | The AMD primitives over the AMDGPU builtins and the device libraries, after v0.1.0 |
| `device/target_spirv` | device | The SPIR-V primitives over the SPIR-V built-ins and OpenCL.std, after v0.1.0 |
| `device/device_math` | device | The SYCL math builtins over the contract's primitives |

The SYCL types that use these (`nd_item`, `atomic_ref`, the group algorithms) belong to API; the
`joint_matrix` types belong to EXTENSIONS.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The target contract and the NVPTX primitives, with the math builtins over libdevice | planned |
| 2 | The host primitives over fibers: barriers, sub-groups and local memory on the host | building |
| 3 | Matrix fragments on NVPTX for half by half into float | planned |
| 4 | Compiler-based barrier lowering for the host target | planned |
| 5 | The AMD primitives: ids, barriers, shuffles, atomics and math over the device libraries | planned |
| 6 | The SPIR-V primitives: ids, barriers, shuffles, atomics and math over OpenCL.std | planned |

## Open questions

1. When does the host target lower barriers in the compiler? CBS needs a pass between the host
   pass's front end and its code generation. Running it means either a pass plugin, which LLVM on
   Windows loads only from builds exporting their symbols for it, or a separate step that links
   LLVM and rewrites the host pass's bitcode.
2. Does any consumer kernel rely on a fixed sub-group size other than 32? NVPTX, RDNA and the host
   default to 32, and Intel SPIR-V lets the driver choose unless the kernel names
   `sub_group_size<N>` (COMPILATION, pages AMD_TOOLS and INTEL_TOOLS). The host can also offer 8
   and 16 when a kernel requests them through a kernel property.
3. Is 256 KiB enough fiber stack for every consumer kernel? A run of the consumers' tests on the
   host device with debug guard pages and stack probes answers it.
4. Do the consumers' medium tests stay inside their 5 s budget on the host device with the
   zero-syscall assembly fiber switch on Linux and `SwitchToFiber` on Windows? Phase 2 measures it.
5. How much `.shared` memory do unrolled loops add to the consumers' kernels that call
   `group_local_memory_for_overwrite` in a loop? The PTX of those kernels, compiled in phase 1,
   answers it.
