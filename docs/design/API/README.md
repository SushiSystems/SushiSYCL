# API

**Status:** Open — phases 1-7 to be verified
**About:** The public interfaces: the SYCL 2020 surface consumers include and the direct interface it is built on, their headers, names, errors, ABI namespace and C++26
**Modules:** none

## Problem

The consumers write standard SYCL: they include `<sycl/sycl.hpp>`, name `sycl::queue`,
`sycl::handler`, `sycl::event` and `sycl::half` in their own public headers, and expect every
spelling, overload and exception the SYCL 2020 specification gives them. Some of their code also
asks which implementation it is built with: sushiruntime tests `SYCL_IMPLEMENTATION_ACPP`,
`SYCL_IMPLEMENTATION_ONEAPI`, `SYCL_IMPLEMENTATION_INTEL`, `__SYCL_COMPILER_VERSION` and
`__ACPP__`.

The specification fixes what the doctrine would otherwise decide. Its headers sit under `sycl/`,
outside the `SushiSYCL/<module>/` paths of the house layout. Its names are snake_case types in `namespace sycl`, where the house
style asks for PascalCase. Its functions report failure by throwing `sycl::exception`, where the
house style lets no exception leave a public function. Revision 13 adds the
`sycl_khr_split_headers` extension, a header per area under `sycl/khr/split_headers/`, so a source
can include less than everything.

The consumers use a known part of the specification. They allocate with USM only and use no buffer,
accessor other than `local_accessor`, image, sampler, kernel bundle or specialization constant, so
v0.1.0 can be complete for that part and say plainly what it leaves out.

The specification also fixes costs that every program pays, whether it needs them or not. Every
command returns an event, and sushiruntime's chain layer reads none of them. A queue is out of
order unless the program asks otherwise, so a command whose dependency was left out runs early.
`memcpy` counts bytes, ids are `size_t` and so 64 bits wide on the device, a work-group size is a
run-time value the compiler cannot size registers or local arrays for, and every call can throw.
The house style asks for one owner per resource, statuses, and types that say which memory a
pointer names. None of this can change in the SYCL surface without breaking the consumers.

## Solution

**Ruling: the SYCL surface follows the specification, and everything under it follows the house
style.** The `sycl` namespace, the `sycl/` header paths and `sycl::exception` are the
specification's; `SushiSYCL::` code below them keeps PascalCase types, statuses instead of
exceptions, and the `<SushiSYCL/<module>/...>` paths. A status becomes an exception in one place,
where the SYCL function returns. The three deviations wait on the owner's ruling (B-2).

**Ruling: SushiSYCL has a second public interface, the direct interface, and the SYCL surface is
built on it.** The direct interface (page [DIRECT](DIRECT.md)) keeps SYCL's model of devices,
in-order queues, USM and kernels written as lambdas. Its types state what SYCL leaves to the
reader: one owner per queue and per allocation, order through explicit marks, one status per queue,
the memory space of a span, 32-bit indices and compile-time group sizes. Every SYCL function with a
direct counterpart forwards to it. The SYCL surface adds what the specification requires and the
direct interface leaves out: a lock that lets threads share a `sycl::queue`, an event for every
command, out-of-order queues, `size_t` ids and exceptions. Both surfaces launch through one path,
and phase 7 measures what the SYCL additions cost on it. The interface and its `direct` tier wait on
the owner (B-9). Phases 4 and 5 come before phase 1, since the SYCL queue issues through them.

The direct interface's names sit in `SushiSYCL`. The layers under it use nested namespaces, such as
`SushiSYCL::Runtime` for the plugin interfaces of RUNTIME, so a direct `Device` and the runtime's
`Device` interface never meet.

**The `sycl/` tree only forwards.** `api/spec_headers` holds `<sycl/sycl.hpp>`, the split headers
of revision 13 and the extension headers at the paths their specifications give, such as
`<sycl/ext/oneapi/experimental/graph.hpp>`. Each one includes the house headers that declare its
names and declares nothing itself. The declarations live in modules named for what they hold, under
the house include paths, inside `namespace sycl { inline namespace sushisycl_v0 { ... } }`.

**The inline namespace is the ABI.** `sushisycl_v0` is part of every mangled SYCL name, so a binary
built against one ABI cannot link against another by accident. A breaking release renames it.
Runtime objects sit behind handles: `sycl::queue` holds an intrusive pointer to the runtime's
queue, which gives the reference semantics the specification asks for (copies share one queue) and
keeps the runtime's layout out of the consumer's binary. Exported functions carry `SUSHISYCL_API`
and everything else is hidden.

**SushiSYCL names itself and no one else.** It defines `SYCL_LANGUAGE_VERSION` as 202012,
`SYCL_IMPLEMENTATION_SUSHISYCL`, and `SUSHISYCL_VERSION_MAJOR`, `_MINOR` and `_PATCH`. It defines no
other implementation's macro, since code behind those uses that implementation's internals. A
feature-test macro of an extension, such as `SYCL_EXT_ONEAPI_GRAPH`, is defined once the extension
covers what the consumers use, and not before. Consumer code that branches on an implementation
gains a SushiSYCL branch in FIRST_RELEASE; code that tests an extension macro needs nothing.

**The C++26 the headers use.** They use what clang 23 and the MSVC STL of Visual Studio 17.14
support today, each checked by its feature-test macro in
`api/config`, which stops the compile with one line naming the missing feature.

| Feature | Use |
| --- | --- |
| `= delete("reason")` | A refused call says why: copying a handler, a kernel that is not device-copyable |
| Pack indexing | Compile-time property lists read by position |
| Explicit object parameters | `vec` swizzles and other members shared across const and non-const without duplicates |
| Structured binding packs, placeholder `_` | Unpacking ranges and ids in the index-space types |
| `std::expected` | The statuses under the API boundary |

Contracts, reflection, expansion statements, `std::execution`, `std::simd`, `inplace_vector` and
`function_ref` are missing from that toolchain and are not used; a fixed-capacity vector of the
runtime takes `inplace_vector`'s place. Consumers that include the headers compile as C++26 under
SushiSYCL, a decision for the owner, since their own code is C++17 and their style says so.

## Literature review

- **SYCL 2020, revision 13**
  ([specification](https://registry.khronos.org/SYCL/specs/sycl-2020/html/sycl-2020.html),
  [revision note](https://www.khronos.org/blog/sycl-revision-13)) defines the interface, the
  header paths, the exception model and the split headers. Revision 11 deprecated `CL/sycl.hpp`,
  `half_precision::` and `accessor::max_size()`; SushiSYCL provides none of them.
- **DPC++** places its declarations in `sycl::_V1`, an inline namespace that carries its ABI
  version; SushiSYCL takes the idea under its own name. DPC++ also keeps a runtime handle behind
  every object, as SushiSYCL does.
- **AdaptiveCpp** and **triSYCL** put most of the interface in headers over a small runtime. The
  split between header templates (kernel launch, index space, math) and runtime entry points
  (queue, memory, devices) follows them.
- **CUDA C++ and CCCL.** A CUDA kernel takes a parameter list, launches on a stream with
  `<<<grid, block>>>`, and reports errors through a sticky last-error call. CCCL's
  [`cuda::launch`](https://nvidia.github.io/cccl/libcudacxx/runtime/launch.html) (CCCL 3.2, CUDA
  13.2) makes the launch a free function over a stream and a configuration from `make_config`, with
  block sizes that can be fixed at compile time and options such as a cooperative launch. The
  direct interface takes the free function, the compile-time group size and options as values; it
  keeps lambdas for the arguments.
- **Kokkos** (Trott et al., IEEE TPDS 2022) puts the memory space and layout of a View in its type,
  gives a team policy scratch memory, and orders work through execution space instances. The direct
  interface takes the memory space in the type and local memory requested at its use. It sets aside
  the View's reference counting: a span borrows, and one owner frees.
- **Alpaka** (Zenker et al., "Alpaka – An Abstraction Library for Parallel Kernel Acceleration",
  IPDPSW 2016, [doi:10.1109/IPDPSW.2016.50](https://doi.org/10.1109/IPDPSW.2016.50)) exposes every
  level of the parallel hierarchy and requires explicit copies between memory levels, over a
  pointer-based memory model. The direct interface exposes groups and sub-groups the same way and
  makes every copy a command.
- **intel/llvm extensions.** `sycl_ext_oneapi_enqueue_functions` submits through free functions
  without an event (RUNTIME); the direct interface takes its form.
  [`sycl_ext_oneapi_free_function_kernels`](https://intel.github.io/llvm/_downloads/8d6cdd7a00e381fbfc901bab66b395c3/sycl_ext_oneapi_free_function_kernels.asciidoc)
  writes a kernel as a plain function with a parameter list; set aside, since a lambda already
  carries the arguments. `work_group_memory`
  ([PR 13725](https://github.com/intel/llvm/pull/13725)) declares local memory where it is used, as
  `local_memory` does.
- **DPC++'s id width.**
  [`-fsycl-id-queries-fit-in-int`](https://www.intel.com/content/www/us/en/docs/dpcpp-cpp-compiler/developer-guide-reference/2025-2/fsycl-id-queries-fit-in-int.html),
  on by default, tells the compiler that SYCL id queries fit in `int` while their type stays
  `size_t`. The SYCL surface keeps that assumption, and `sushisycl++` honours the `-fno-` form; the
  direct interface makes the 32-bit width the type.
- **Codeplay's study of SYCL mistakes**
  ([2023](https://codeplay.com/portal/blogs/2023/08/31/my-summer-of-bad-code-an-investigation-of-common-pitfalls-when-writing-sycl-code))
  found unsynchronised commands easy to write, and names waits at the end of each command group, or
  an in-order queue, as fixes. The direct interface has in-order queues only.
- **CUDA's stream-ordered allocator**
  ([driver API](https://docs.nvidia.com/cuda/cuda-driver-api/group__CUDA__MALLOC__ASYNC.html))
  allocates and frees in a stream's order, so an array's lifetime follows its queue. The PTX
  directives `.reqntid` and `.maxntid` let `ptxas` allocate registers for a known group size.
- **`std::mdspan`** ([P0009](https://wg21.link/P0009), C++23) gives multidimensional views with
  a chosen index type and layout; the direct interface returns one over device memory.
- **C++26** ([P2996](https://wg21.link/P2996) reflection, [P2900](https://wg21.link/P2900)
  contracts, [P2300](https://wg21.link/P2300) `std::execution`, [P1928](https://wg21.link/P1928)
  `std::simd`). Reflection would let the library check that every member of a kernel object is
  device-copyable; contracts would carry the SYCL preconditions. Both are Open question 2, waiting
  for clang.

## Design

### What v0.1.0 implements

| Area | Implemented | Left out |
| --- | --- | --- |
| Platform, device, context, selectors | Every info query and aspect the consumers ask, and the rest of the specification's tables | `get_info` of a descriptor a backend cannot answer throws `errc::invalid` |
| Queue, handler, event | Submission, shortcuts, `depends_on`, `host_task`, `in_order`, `enable_profiling`, `wait`, `wait_and_throw` | `ext_oneapi_discard_events` (deprecated by its vendor) |
| USM | `malloc_*`, `aligned_alloc_*`, `free`, `get_pointer_type`, `get_pointer_device`, `usm_allocator`, `memcpy`, `memset`, `fill`, `prefetch`, `mem_advise` | |
| Index space | `range`, `id`, `item`, `nd_range`, `nd_item`, `group`, `sub_group` | Hierarchical `parallel_for_work_group` |
| Kernel-side | `local_accessor`, `atomic_ref`, `atomic_fence`, group algorithms, `reduction`, `multi_ptr`, `address_space_cast` | |
| Types and math | `half`, `vec` with swizzles, `marray`, `bit_cast`, the math builtins | |
| Errors | `exception`, `errc`, `exception_list`, `async_handler` | |
| Memory objects | | Buffers, accessors other than `local_accessor`, images, samplers |
| Kernel bundles | | Bundles, online compilation, specialization constants |
| Interoperation | | `get_native`, `make_*`, `interop_handle` |

The left-out areas have no declarations, so a source that uses one fails to compile at the line
that names it.

### Events

**A SYCL event records no backend marker until it is used.** An event of an in-order queue is a
value: the queue's handle and the command's sequence number, with no pooled object behind it. The
backend marker is recorded the first time the event is waited on, queried or named as a
dependency, through the direct queue's `mark()`, and the SYCL queue keeps it in a ring keyed by
sequence number. The ring has its own lock, apart from the queue's: recording a marker takes both,
and reading one takes only the ring's, so a lease (page DIRECT), which records one marker for every
event given out before it, leaves every wait able to proceed. If later commands have been issued by then, the marker lands after them, and a
wait on it waits for those as well; for an issued command that is never too little. A dependency on
such a marker cannot close a cycle, because no command issued before the dependent existed can
depend on it. A command held behind a host task gets its marker when it is issued, and a wait on
it from the host task it is held behind is refused (RUNTIME), so holds add no cycle either.
Recording a marker for another queue's event takes that queue's lock, on the dependency path only.
A profiling queue is a timed direct queue that records a marker before and after every command, as
BACKENDS' profiling row has it.

### Out-of-order queues

An out-of-order `sycl::queue` is four direct queues. A command without dependencies goes to the
next queue in turn; one with dependencies goes to a queue that runs `after` their marks. Its events
are values too, naming the direct queue and the sequence number.

### Failures

A synchronous failure becomes a `sycl::exception` with its `errc` where the SYCL function returns.
An asynchronous one, a kernel fault the direct queue reports or an exception a host task threw,
joins the list of the queue's context: `wait` calls the direct `finish()` and moves the failure it
returns into that list, so clearing the direct queue's failure loses nothing. A device-fatal
failure stays with every queue of the device (page DIRECT). The list reaches the context's
`async_handler` at `wait_and_throw` or `throw_asynchronous`; without a handler the default one logs
FATAL and ends the program. A SYCL host
task runs inside a wrapper that catches what it throws and returns success to the direct queue, so
the commands after it run, as the specification has it.

### Reductions

`parallel_for(range, reduction(ptr, op), kernel)` combines inside a work-group with the group
algorithms, then combines the work-group results with one atomic per work-group when the type and
operator have a native atomic, and with a second kernel otherwise. The two-level combine is
`direct/transform_reduce`'s, shared with the direct interface, and it takes the start value as a
mode: the direct command and `initialize_to_identity` start from the identity, and a SYCL reduction
without that property combines with the value `ptr` already holds.
`property::reduction::initialize_to_identity` writes the identity before the first kernel. The
choice is made at compile time from the type and operator.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `api/spec_headers` | api | The `sycl/` tree: forwarding headers only |
| `api/config` | api | The language and implementation macros and the C++26 feature checks |
| `api/exceptions` | api | `exception`, `errc`, `exception_list`, `async_handler`, the status-to-exception boundary |
| `api/devices` | api | `platform`, `device`, `context`, selectors, info descriptors, aspects, `backend` |
| `api/queues` | api | `queue`, `handler`, `property_list`, the out-of-order queue, the SYCL launch templates over `direct/launch` |
| `api/events` | api | `event` values and their lazy markers |
| `api/direct_lease` | api | `lease` and `QueueLease`: a direct queue under a SYCL queue's lock, with no way to move it out |
| `api/usm` | api | The USM functions and `usm_allocator` |
| `api/index_space` | api | `range`, `id`, `item`, `nd_range`, `nd_item`, `group`, `sub_group` |
| `api/vector_types` | api | `half`, `vec`, `marray`, `bit_cast` |
| `api/memory_spaces` | api | `multi_ptr`, `address_space_cast`, `local_accessor` |
| `api/atomics` | api | `atomic_ref`, `atomic_fence`, memory orders and scopes |
| `api/group_algorithms` | api | Barriers, broadcast, reductions, scans, shifts, permutes, predicates |
| `api/math` | api | The math builtins over `device/device_math` |
| `api/reduction` | api | `reduction` and its kernel strategy |

`direct/kernel_entry` holds the `sycl_kernel_entry_point` function and the `sycl_kernel_launch`
template of COMPILATION, the one place where the front end's contract meets the runtime; `api/queues`
launches through `direct/launch`, with SYCL shapes that model `LaunchShape`. `backend` is an
enumeration over a 32-bit value that each plugin supplies. It names `opencl`,
`ext_oneapi_level_zero`, `ext_oneapi_cuda` and `ext_oneapi_hip`, the names consumer code already
switches on, and `ext_sushisycl_host`. A new plugin works without a name there, and giving it one is
an addition to the API.

The direct interface's modules, in the `direct` tier between `compiler` and `api`:

| Module | Tier | Owns |
| --- | --- | --- |
| `direct/commands` | direct | The `Commands`, `LaunchShape` and launch option concepts |
| `direct/device_list` | direct | `Device`, `DeviceKind`, `devices`, `find_device` and typed queries |
| `direct/command_queue` | direct | `Queue`, `QueueOptions`, `Mark` and `elapsed` |
| `direct/arrays` | direct | `Array`, the `MemorySpace` concept, the three spaces and their aliases, `DeviceSpan` and `as_mdspan` |
| `direct/memory_commands` | direct | `copy` and `fill` |
| `direct/work_groups` | direct | `WorkGroup`, `SubGroup`, `LocalSpan`, `barrier`, `local_memory`, `dynamic_local` and the group algorithms |
| `direct/launch_shapes` | direct | `Range`, `Range64`, `Index`, `Index64`, `GroupSize`, `GroupItem` and `in_groups` |
| `direct/launch_options` | direct | `DynamicLocal` and `Cooperative` |
| `direct/kernel_entry` | direct | `LaunchArgument`, the `sycl_kernel_entry_point` function and `sycl_kernel_launch` |
| `direct/launch` | direct | `launch` |
| `direct/transform_reduce` | direct | `transform_reduce`, `Minimum`, `Maximum` and the two-level combine |
| `direct/host_commands` | direct | `run_on_host` |
| `direct/recording` | direct | `Recorder`, `Graph`, `Executable` and `run` |

The same-tier edges, which join the tier's list with the modules: `command_queue` on `device_list`;
`arrays` on `command_queue`; `memory_commands` on `commands` and `arrays`; `launch_shapes` on
`commands` and `work_groups`; `launch_options` and `kernel_entry` on `commands`; `launch` on
`commands`, `launch_shapes`, `launch_options` and `kernel_entry`; `transform_reduce` on `launch`,
`launch_shapes`, `work_groups` and `arrays`; `host_commands` on `commands`; `recording` on
`commands`, `device_list` and `command_queue`. `api/group_algorithms` forwards to `direct/work_groups`,
`api/reduction` to `direct/transform_reduce` and `api/queues` to `direct/launch`.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Devices, queues, events, handler, exceptions and USM: a USM kernel runs end to end | planned |
| 2 | The kernel-side interface: index space, local accessors, atomics, group algorithms, vector types and math | planned |
| 3 | Reductions | planned |
| 4 | Direct queues and memory: devices, queues, marks, statuses, arrays, copies, fills, host commands, and `<mdspan>` on both standard libraries | planned |
| 5 | Direct launch: ranges, groups, the kernel entry point, the work-group interface and local memory | planned |
| 6 | Direct `transform_reduce` and graph recording | planned |
| 7 | The direct interface measured: launch path, index width, group size and compile time | planned |

## Open questions

1. Do buffers and accessors join a later release? No consumer uses them; SYCL-CTS needs them, and
   conformance needs the CTS.
2. When clang ships reflection and contracts, which checks move to them? The first candidate is
   a kernel object's members: each device-copyable, and none a reference, which today passes every
   check and faults on the GPU (page DIRECT).
3. Is `202012` right for `SYCL_LANGUAGE_VERSION` under revision 13? The value the specification
   gives for the revision settles it.
4. Should a direct `Queue` model a `std::execution` scheduler once the toolchain ships P2300, so
   that `bulk` on it launches a kernel?
5. How does a static group size reach an NVPTX kernel as `.reqntid`: through the front end's
   `reqd_work_group_size` on the entry point, or through a step of COMPILATION's device pass? A probe
   compile decides.
6. Should a debug build track which queues used an array, to catch a free in the owner queue's order
   that comes before another queue's use?
7. Does the lazy marker pay? Its benefit is the `cuEventRecord` it skips per command. The chain
   rows of sushiruntime's comparison, run with eager and lazy markers, decide whether it stays.
8. Four direct queues for an out-of-order SYCL queue is a guess. A measurement with the consumers'
   out-of-order queues decides the number.
