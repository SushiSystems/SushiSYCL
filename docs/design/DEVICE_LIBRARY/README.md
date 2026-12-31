# Device library

**Status:** Open — phases 4, 5 to be verified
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
functions that meets the contract `is_target_intrinsics_v` checks: the place in the sub-group, the
barrier and the group algorithms over either group, atomics by order and scope, fences, local
memory, the math primitives and the matrix fragment operations. The SYCL kernel-side types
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
worker thread as a plain loop until a work-item waits; from then on each suspended work-item keeps a
fiber, `group_barrier` switches to the next one, and the group passes the barrier when its last
work-item arrives. A kernel that never waits takes no fiber. A sub-group is up to 32 consecutive
work-items; when `local_range` is not a multiple of 32, the last sub-group holds `local_size % 32`
active work-items (`get_local_range()` returns that active count, `get_max_local_range()` returns
32), and its barrier and collectives wait only for those active fibers. A cooperative
(`use_root_sync`) launch runs each work-group on a thread of its own (BACKENDS) instead of one after
the other on the threads the ranges use: `sushiblas`'s `ticketed_launch.hpp` spins on
atomic tickets across co-resident work-groups, and a group that spins would never leave its thread
to the group it waits for. Atomics are clang's `__atomic_*` builtins with the same
orders, since `std::atomic_ref` arrived in C++20 and the headers start at C++17, and scope has no
effect on the host because all of its memory is one address space. Math calls `<cmath>`; what a
`half` needs is computed in `float` and rounded.

**Ruling: on the host, `nd_range` kernels that wait run on fibers.** A kernel pays a fiber switch
per work-item per barrier, and a sub-group collective pays one for each of the sub-group's 32
work-items. Meyer et al. measured library fibers up to orders of magnitude behind compiler-based
barrier lowering. The consumers' medium tests show whether they stay inside their budgets at that
cost (Open question 3).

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
synchronises the work-group; `group_local_memory_for_overwrite` skips construction. Both are built
on this primitive, through `local_memory` of `direct/work_groups`.

**AMD and Intel.** `device/target_amdgcn` reads ids through clang's `__builtin_amdgcn_workitem_id_*`
and `__builtin_amdgcn_workgroup_id_*`, waits with `__builtin_amdgcn_s_barrier`, shuffles with
`__builtin_amdgcn_ds_bpermute`, takes atomics from the `__scoped_atomic_*` builtins as NVPTX does,
calls the device libraries' `__ocml_*` functions for math, and runs wave32 on RDNA (COMPILATION,
page AMD_TOOLS). `device/target_spirv` calls the `__spirv_*` built-in functions that the translator
turns into SPIR-V instructions, and its math becomes OpenCL.std instructions through
`__spirv_ocl_*`, so it links no library; sub-group width is chosen by Intel's compiler unless the
kernel requests `sub_group_size<N>` (COMPILATION, page INTEL_TOOLS). Neither lists a matrix
combination.

**Local memory of a GPU comes from the front end on every target.** `__sycl_allocateLocalMemory`
gives static memory and `__sycl_dynamicLocalMemoryPlaceholder` the memory whose size the launch
names. `device/gpu_builtins` declares both, together with the numbers clang gives orders and scopes,
so the three GPU targets share one spelling. On NVIDIA and AMD the dynamic memory is a symbol whose
size the launch sets; in SPIR-V it is a second argument of the kernel, which the `level_zero` plugin
sets.

**`half`** holds 16 bits and computes in `float`, whose 24 bits of precision are enough that
rounding a sum, product, quotient or square root back gives the result a 16-bit operation gives. The
target supplies the two conversions. The host's are written with integers, because clang turns a
`_Float16` conversion on x86-64 into a call of a compiler-rt function that Windows links from
nowhere. NVPTX converts with `_Float16`, and clang 23 joins the conversions with the operation
between them: a sum of two `half` compiles to one `add.rn.f16`. `api/vector_types` specialises
`std::numeric_limits<sycl::half>`.

**The math of the standard library works in kernels.** SYCL 2020 promises `sycl::sin` in a kernel and
not `std::sin`, but code that the host and a kernel share calls `std::sin`: sushiengine's headers hold
about 1,600 such calls, and DPC++ compiles them. `device/device_math` defines the C library's names
over its own functions, once for all GPU targets, so `std::sin` and `sycl::sin` are one function on
a device. The functions of `long double` stay undefined, since no GPU has that type.

**`std::complex` works in kernels too, with either library.** sushiblas divides complex tensors with
it. GCC's library multiplies and divides through the complex type of C, for which clang calls
`__mulsc3` and `__divsc3`, and takes the rest from the C library: 19 functions for each of `float`
and `double`, `cexpf` and `cabs` among them. `device/device_math` defines all of these over structs
of its own, and clang binds the calls in a kernel to them. The structs give the results Annex G of C
lists for infinities and for no number. Microsoft's library computes with templates of its own and
needs three functions, an exponential, a hyperbolic cosine and a hyperbolic sine, each times a
factor. Its results among infinities are its own.

GCC's library also holds formulas for a C library without complex functions, and clang uses them for
CUDA. They were set aside, because they are wrong for common numbers: the hyperbolic tangent of 100
is no number, the square root of 2e38 overflows in `float`, and that of -4 - 0i lies on the wrong
side of the cut.

**`joint_matrix` on the host.** The types and functions compile in the host pass, so a source that
holds a matrix kernel still builds with `host` among its targets. The host device lists no matrix
combination, and a matrix operation reached on it stops the program with one line naming the
operation, through the contract's `refuse`. sushiblas chooses its matrix path from the device's
architecture, which on the host device is `x86_64`, so the host device never reaches it;
FIRST_RELEASE checks that with sushiblas's tests.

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
  miscompiles, and recommend CBS. SushiSYCL takes fibers because they need no compiler pass. CBS
  needs an LLVM pass in the host pass, which on Windows means a plugin that LLVM loads only from
  builds exporting their symbols for it.
- **DPC++'s matrix extension**
  ([sycl_ext_oneapi_matrix](https://github.com/intel/llvm/blob/sycl/sycl/doc/extensions/experimental/sycl_ext_matrix/sycl_ext_oneapi_matrix.asciidoc))
  maps `joint_matrix` on NVIDIA GPUs to the WMMA builtins. SushiSYCL follows the same mapping for
  the combination sushiblas uses.
- **Complex functions.** W. Kahan, "Branch Cuts for Complex Elementary Functions, or Much Ado About
  Nothing's Sign Bit" (*The State of the Art in Numerical Analysis*, 1987), gives formulas for the
  inverse functions and the hyperbolic tangent that keep their precision and their side of the cut.
  `device/device_math` computes them by his formulas.
- **Windows fibers**
  ([Microsoft](https://learn.microsoft.com/en-us/windows/win32/procthread/fibers)) switch in user
  mode with no system call. On Linux, `swapcontext` executes a `rt_sigprocmask` system call on every
  switch; `foundation/fiber` uses a System V ABI callee-saved register switch in assembly, as
  Boost.Context does, switching purely in user mode with zero system calls.

## Design

### The target contract

`device/target_contract` declares what is asked of a target, as the C++17 trait
`is_target_intrinsics_v<T>` (API, Solution). Its groups:

| Group | Primitives |
| --- | --- |
| Constants | `K_MAX_KERNEL_PARAM_BYTES`, the largest kernel object a launch passes: 4,352 on NVIDIA, 4,096 on AMD, 2,048 in SPIR-V |
| Sub-group | `sub_group_id()`, `sub_group_count()`, `sub_group_local_id()`, `sub_group_size()`, `sub_group_max_size()` |
| Synchronisation | `barrier(group, scope)`, `fence(order, scope)` |
| Group algorithms | `select(group, x, source)`, `reduce(group, x, op)`, `any(group, x)`, `inclusive_scan(group, x, op)`, `exclusive_scan(group, x, first, op)` |
| Atomics | `atomic_load`, `atomic_store`, `atomic_exchange`, `atomic_compare_exchange`, `atomic_add`, `atomic_min`, `atomic_max`, `atomic_and`, `atomic_or`, `atomic_xor`, each with an `AtomicAccess`: order, scope and memory |
| Range groups | `K_RANGE_GROUP_SIZE`, the work-items of a group that serves a plain range: 1 on the host, whose compiler then vectorises the loop over a part, and 256 on a GPU |
| Local memory | `dynamic_local_base()`, `static_local<Size, Align>()` |
| Math | the scalar functions for `float` and `double`, and the conversions `widen_half` and `narrow_to_half` |
| Refusal | `refuse(operation)`, which ends a kernel that asks for what the device lacks: one FATAL line and the end of the program on the host, a trap on a GPU |
| Fixed sizes, for a target whose device starts the kernel | `fix_group_size<Slices, Rows, Columns>()` and `fix_sub_group_size<Size>()`, which hand the compiler of the device what the kernel fixes (COMPILATION, page CODE_GENERATION); AMD's takes neither |
| Matrix, for a target that has it | `K_FRAGMENT_EDGE`, the types `HalfFragment` and `SumFragment`, and the loads, the store, the fills and the multiply-add of 16-bit factors into a sum of `float` |

`group` is a `GroupScope`, the work-group or the sub-group. Every target offers all rows but the
last two. The host needs no fixed sizes, and `takes_fixed_sizes_v<T>` asks for them; the trait
`has_half_products_v<T>` asks for the last row: only NVIDIA's target has it. A subtraction adds the
negated operand, so it is no primitive.

**Ruling: a target without products refuses them when the kernel runs.** One source holds the
kernels of every device, and a launch picks among them by the device's architecture, so an operation
of another vendor has to compile. SPIR-V has no instruction that ends a kernel: the translator drops
the trap, and a refused operation leaves values nobody wrote. The device lists no combination, so a
program that asks first never gets there.

The place of a work-item in its group is no primitive. The target's invoker passes it to the kernel
as a `WorkItemPlace`, the indices of the group and of the work-item within it, and the shape of the
launch turns that into the `nd_item` (API). A read of an id is then a read of a member: on the host
no call reaches the thread's state, and on a GPU the special registers are read once at the entry.

The group algorithms belong to the target and not to shared code over shuffles. A GPU reduces with
shuffles in a sub-group and through local memory in a work-group. Whether a value is true for one of
its lanes it learns with one instruction, `vote.sync`, a ballot or `OpGroupNonUniformAny`, so `any`
is a primitive beside `reduce`, whose five shuffles would answer the same. For a work-group NVIDIA has
`bar.red.or`, a barrier that combines the values, so its `any` takes no static local memory. On the
host, one thread holds every value of the group, so one pass over the values is the whole reduction,
and shuffles would only add fiber switches.

**Ruling: `select` takes any source and compares none with the size of the group.** SYCL leaves the
value unspecified when the source is outside the group (`select_from_group`, the shifts and
`permute_group_by_xor`), and `shfl.sync.idx` reads the low five bits of a lane by itself. The
comparison cost a test, a selection and the size of the sub-group for each shuffle in the solve loops
of sushiblas's `trsv`. No source may reach outside memory: the GPUs exchange through one shared slot,
and the host gives the work-item its own value.

**Ruling: `IsNan` compares a `float` with itself and reads the bits of the other types.** An SM of the
GA102 has 128 lanes for `float`, 64 for integers and 2 for `double`, so the integer test is the cheap
one for `double` alone. Under `-ffast-math` clang takes the comparison for false, and there `float`
reads its bits too.

`device/current_target` includes the header `__SUSHISYCL_TARGET_HEADER__` names, or the host's, and
holds the target to the trait with a `static_assert`. The SYCL types never name a target; they name
`CurrentTarget`. Choosing the target is this module's whole job, as composing the runtime is
`runtime/runtime_root`'s, so it alone depends on a concrete target. The host stays the default
inside it: a compiler that runs without the driver defines no macro and still parses kernel bodies.
A new target is a module and a driver row, and leaves this one as it is.

### Kernel-side types over the contract

`device/device_math` writes each SYCL math function once, as a function object over one number, from
the contract's scalar primitives. `api/math` gives those objects their SYCL names and applies them
to the elements of a `vec`, a view of one or a `marray`, so a new target supplies scalars only and a
new function is one object. `direct/work_groups` puts the barrier, the group algorithms and local
memory behind the types `WorkGroup` and `SubGroup`, and derives shifts, permutes and predicates from
them; `api/group_algorithms` gives those the names of SYCL.

### The host range loop

The host pass gives each kernel type a `HostKernel` of `device/target_host`, a table of the
functions that run it, and the table's address is the kernel's handle on the host device.
`run_range` takes the kernel object and a `RangeChunk`, consecutive items of the range, and calls
the kernel's body for each. The items of a chunk are walked row by row, so the inner loop runs over
the last dimension alone and the compiler can vectorise it. A range kernel has no barrier and takes
no fiber.

### The host work-group

Each worker of the host backend has a `WorkGroupRunner` of `backend/work_group_runner`, which runs
one work-group at a time and keeps its fibers and its local memory for the next. The kernel's code
sees only `GroupContext` of `device/target_host`: the place of the group, three counters, and the
interface `GroupServices`, which the runner implements. So the code compiled into a user's binary
names no backend, and the runner is tested without a stream.

- **Turns.** `run_group` calls the kernel for the next work-items in a loop. When one waits, the
  runner goes on with the next work-item on another fiber. When one ends while others wait, the loop
  ends and its fiber serves whoever can go on. The runner prefers the sub-group it is in, so a
  sub-group's exchange never mixes with another's.
- **Exchange.** A work-item writes its value into the buffer of the barrier's next pass and waits.
  The last one to arrive combines the values before the others read them, so a reduction over the
  whole group costs one barrier. Two buffers per scope take turns.
- **A barrier the others never reach** cannot be left. The runner finds no work-item that can run,
  writes one `FATAL` line and ends the program, where a GPU would hang.

A fiber's stack reserves 256 KiB and commits pages as it grows. On Linux, the stacks come in slabs
of 256, one `mmap` each, since one mapping per fiber on a machine with 64 threads would pass Linux's
default `vm.max_map_count` of 65,530. The first 64 stacks of a worker end at a guard page; the
others share their slab's mapping, because each guard page splits it in three. A group of the
largest size, 1,024, takes 256 MiB of address space per worker.

`foundation/fiber` owns the stacks and the switch: `CreateFiberEx` and `SwitchToFiber` on Windows,
and on Linux a zero-syscall System V assembly register switch for x86-64 and AArch64. Because CI
builds and tests under both AddressSanitizer and ThreadSanitizer, it notifies the sanitisers across
every switch using `__sanitizer_start_switch_fiber` / `__sanitizer_finish_switch_fiber` under ASan
and `__tsan_create_fiber`, `__tsan_switch_to_fiber` and `__tsan_destroy_fiber` under TSan (guarded
by the compiler's sanitiser feature checks). No other module holds a platform check.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `foundation/fiber` | foundation | User-mode execution contexts, one adapter per platform |
| `device/target_contract` | device | The contract of a target as a trait, and the types it speaks in: `GroupScope`, `MemoryOrder`, `MemoryScope`, `MemorySpace`, `AtomicAccess`, `WorkItemPlace` |
| `device/current_target` | device | `CurrentTarget`, the computed include of the target the driver names |
| `device/gpu_builtins` | device | What clang gives every GPU target alike: scoped atomics, both kinds of local memory, 16-bit numbers; and the `memcmp` the standard library calls |
| `device/shuffle_groups` | device | Reductions and scans over the shuffles of a sub-group and the local memory of a work-group |
| `device/target_nvptx` | device | The NVPTX primitives |
| `device/target_host` | device | The host primitives over `GroupContext`, the two loops and `HostKernel` |
| `device/target_amdgcn` | device | The AMD primitives over the AMDGPU builtins and the device libraries |
| `device/target_spirv` | device | The SPIR-V primitives over the SPIR-V built-ins and OpenCL.std |
| `device/device_math` | device | The SYCL math functions over one number, the functions of a complex number, the 16-bit number, and the math names of the C library, over the contract's primitives |

`backend/work_group_runner`, which implements `GroupServices`, belongs to BACKENDS. The SYCL
types that use these (`nd_item`, `atomic_ref`, the group algorithms) belong to API; the
`joint_matrix` types belong to EXTENSIONS.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | The target contract and the NVPTX primitives, with the math builtins over libdevice | verified |
| 2 | The host primitives over fibers: barriers, sub-groups and local memory on the host | verified |
| 3 | Matrix fragments on NVPTX for half by half into float | verified |
| 4 | The AMD primitives: ids, barriers, shuffles, atomics and math over the device libraries | built |
| 5 | The SPIR-V primitives: ids, barriers, shuffles, atomics and math over OpenCL.std | built |

## Open questions

1. Does any consumer kernel rely on a fixed sub-group size other than 32? NVPTX, RDNA and the host
   default to 32, and Intel SPIR-V lets the driver choose unless the kernel names
   `sub_group_size<N>` (COMPILATION, pages AMD_TOOLS and INTEL_TOOLS). The host can also offer 8
   and 16 when a kernel requests them through a kernel property.
2. Is 256 KiB enough fiber stack for every consumer kernel? A run of the consumers' tests on the
   host device with debug guard pages and stack probes answers it.
3. Do the consumers' medium tests stay inside their 5 s budget on the host device? With
   `SwitchToFiber` on a Ryzen 5 7600X, a work-item costs about 1 ns without a barrier, 0.1 to 0.2 µs
   with one, and 0.04 to 0.09 µs for each further one (`sy bench`, groups of 64 to 1,024, other
   programs running). sushiruntime, sushiblas and sushiai have run their tests on it; their times
   have not been read against the budget (FIRST_RELEASE).
4. How much `.shared` memory do unrolled loops add to the consumers' kernels that call
   `group_local_memory_for_overwrite` in a loop? The PTX of those kernels answers it.
