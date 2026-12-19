# Device library

**Status:** Open — phases 1-4 to be verified
**About:** The code a kernel runs: work-item queries, barriers, sub-groups, atomics, math, half and matrix fragments, written once per device target
**Modules:** none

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
functions that satisfies the concept `TargetIntrinsics`: work-item and group ids and ranges, the
work-group barrier, the sub-group barrier and shuffles, atomics by order and scope, fences, the
base of local memory, the math primitives and the matrix fragment operations. The SYCL kernel-side
types (`nd_item`, `group`, `sub_group`, `atomic_ref`, the group algorithms, the math builtins) are
written once, over `CurrentTarget`. The driver chooses the target by defining
`__SUSHISYCL_TARGET_HEADER__` for each pass, and one computed `#include` pulls it in, so a new target
adds a module and a driver row and leaves every SYCL type as it is.

**NVPTX.** Ids and ranges read the PTX special registers through clang's `__nvvm_read_ptx_sreg_*`
builtins. The barrier is `__nvvm_bar_sync`, shuffles are `__nvvm_shfl_sync_*` with a full mask,
atomics and fences are clang's `__scoped_atomic_*` builtins, math calls libdevice's `__nv_*`
functions, which the driver links into the device pass. Matrix fragments use clang's
`__hmma_m16n16k16_*` builtins, the ones its CUDA `mma.h` uses. The sub-group is the warp: size 32.

**Host.** A range kernel cannot hold a barrier, so the host target runs it as a plain loop over a
chunk of the range, which the compiler is free to vectorise. An `nd_range` work-group runs on one
worker thread with one fiber per work-item: `group_barrier` switches to the next fiber, and the
group passes the barrier when its last work-item arrives. A sub-group is 32 consecutive work-items;
its collectives go through an exchange buffer of 32 slots and a barrier of those 32 fibers. Atomics
are `std::atomic_ref` with the same orders, and scope has no effect on the host because all of its
memory is one address space. Math calls `<cmath>`.

**Ruling: on the host, `nd_range` kernels run on fibers in v0.1.0.** Range kernels run as plain
loops. An `nd_range` kernel pays a fiber switch per work-item per barrier, and a sub-group
collective pays one for each of the sub-group's 32 work-items. Meyer et al. measured library fibers
up to orders of magnitude behind compiler-based barrier lowering. Whether the consumers' medium tests
stay inside their budgets at that cost is measured in phase 2 (Open question 4); compiler-based
lowering for the host is phase 4.

**Local memory.** A `local_accessor` holds an offset into the work-group's dynamic local memory.
The specification constructs it with the command's handler, which hands it the next offset and adds
its size to the command's total. The launch passes that total as the dynamic shared memory size on
NVPTX, or as the size of a per-worker buffer on the host.
Static local memory is the contract primitive `static_local<T, Tag>()`. On NVPTX it is a
`sycl_global_var` variable template in address space 3, declared in the target's system header,
which the probe showed compiling to a `.shared` array. On the host it is a slot of the worker's local
memory arena, handed out the first time a work-group reaches the call site. EXTENSIONS'
`group_local_memory_for_overwrite` and the direct interface's `local_memory` (API) call it with a tag that is a defaulted template argument
`auto = []{}`, which gives every call site its own type and so its own memory.

**`half`** wraps `_Float16` on both targets. Clang supports `_Float16` on NVPTX and on x86-64, so
one definition serves both and arithmetic follows each target's rules.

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
  replaced it with a compiler transformation in its host pass
  ([hipSYCL 0.9.2](https://adaptivecpp.github.io/hipsycl/release/cpu/extension/nvc++/hipsycl-0.9.2)).
  Meyer, Alpay, Hack, Fröning and Heuveline ("Implementation Techniques for SPMD Kernels on CPUs",
  IWOCL 2023, [doi:10.1145/3585341.3585342](https://doi.org/10.1145/3585341.3585342)) compare
  library fibers, PoCL's deep loop fission and continuation-based synchronisation (CBS). They report
  CBS ahead of fibers by up to orders of magnitude, show a class of kernels that deep loop fission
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
- **Windows fibers** ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/procthread/fibers))
  switch in user mode with no system call. On Linux, `swapcontext` also saves the signal mask with
  a system call; Boost.Context's assembly switch avoids it. The Linux adapter measures both.

## Design

### The target contract

`device/target_contract` declares the concept `TargetIntrinsics`. Its groups:

| Group | Primitives |
| --- | --- |
| Index space | `local_id(d)`, `local_range(d)`, `group_id(d)`, `group_range(d)`, `sub_group_local_id()`, `sub_group_id()`, `sub_group_range()` |
| Synchronisation | `work_group_barrier(scope)`, `sub_group_barrier()`, `fence(order, scope)` |
| Sub-group exchange | `shuffle(x, lane)`, `shuffle_xor(x, mask)`, `shuffle_down(x, delta)`, `shuffle_up(x, delta)`, `ballot(p)` for 32-bit and 64-bit words |
| Atomics | `load`, `store`, `exchange`, `compare_exchange`, `fetch_add`, `fetch_min`, `fetch_max`, `fetch_and`, `fetch_or`, `fetch_xor`, each by order, scope and address space |
| Local memory | `dynamic_local_base()`, `static_local<T, Tag>()` |
| Math | the scalar primitives the builtins expand from, for `float`, `double` and `half` |
| Matrix | load, store, fill and multiply-add of the fragments of each supported combination |

Every target module ends with `static_assert(TargetIntrinsics<ThisTarget>)`, and a compile test per
target holds it there. The SYCL types never name a target; they name `CurrentTarget`.

### Kernel-side types over the contract

`device/device_math` expands each SYCL math builtin over scalars, `vec` and `marray` from the
contract's scalar primitives, so the overload sets exist once. The group algorithms are written
over the sub-group exchange and the barrier: a work-group reduction reduces inside each sub-group by
shuffles, writes one value per sub-group to local memory, passes a barrier and reduces those values
in the first sub-group. The same code runs on NVPTX and on the host, where the shuffles go through
the exchange buffer.

### The host work-group

The host backend calls the host invoker of an `nd_range` kernel once per work-group, on one of its
workers, and passes it that worker's `WorkGroupContext`, a type of `device/target_host` that holds
the fiber cache, the local memory arena and the 32-slot exchange buffers. The invoker takes
`local_range` fibers from the cache, starts one per work-item, and runs them in turn; a fiber gives
up the thread at a barrier or at its end. The cache keeps fibers between groups, so the steady state
creates none. The backend depends on `device/target_host` for the context type, and the invoker
never names the backend.

A fiber's stack reserves 256 KiB and commits pages as it grows. A work-group of 1024 work-items
reserves 256 MiB of address space, and twelve workers reserve 3 GiB of the 128 TiB a 64-bit Windows
process can address; the memory committed is a few pages per work-item.

`foundation/fiber` owns the context: create, switch and delete, with `fiber_windows.cpp` on
`CreateFiberEx` and `SwitchToFiber` and `fiber_linux.cpp` on `makecontext` and a switch chosen by
measurement. No other module holds a platform check.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/fiber` | foundation | User-mode execution contexts, one adapter per platform |
| `device/target_contract` | device | The concept `TargetIntrinsics` and the computed include of the current target |
| `device/target_nvptx` | device | The NVPTX primitives |
| `device/target_host` | device | The host primitives over fibers |
| `device/device_math` | device | The SYCL math builtins over the contract's primitives |

The SYCL types that use these (`nd_item`, `atomic_ref`, the group algorithms) belong to API; the
`joint_matrix` types belong to EXTENSIONS.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The target contract and the NVPTX primitives, with the math builtins over libdevice | planned |
| 2 | The host primitives over fibers: barriers, sub-groups and local memory on the host | planned |
| 3 | Matrix fragments on NVPTX for half by half into float | planned |
| 4 | Compiler-based barrier lowering for the host target | planned |

## Open questions

1. When does the host target lower barriers in the compiler? CBS needs a pass between the host
   pass's front end and its code generation. Running it means either a pass plugin, which LLVM on
   Windows loads only from builds exporting their symbols for it, or a separate step that links
   LLVM and rewrites the host pass's bitcode.
2. Does any consumer kernel rely on a sub-group size other than 32? Both targets fix it at 32.
   The host could offer 8 and 16 too, if a consumer asks for them through a kernel property.
3. Is 256 KiB enough fiber stack for every consumer kernel? A run of the consumers' tests on the
   host device with stack probes answers it.
4. Do the consumers' medium tests stay inside their 5 s budget on the host device? Phase 2 measures
   the cost of a fiber switch, and of a sub-group collective's 32 switches, on those tests.
5. Does a defaulted template argument `auto = []{}` give every call site its own type under the
   intel/llvm clang, as `static_local`'s users rely on? A probe compile with two call sites in one
   function and one in a template instantiated twice settles it.
