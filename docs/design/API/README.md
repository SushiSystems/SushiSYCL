# API

**Status:** Open — phases 5, 8 to be verified
**About:** The public interface: the SYCL 2020 surface consumers include and the direct tier it launches through, its headers, names, errors, ABI namespace and language modes from C++17 to C++26
**Modules:** `modules/foundation/version/`, `modules/direct/`, `modules/api/`, `modules/umbrella/`

## Problem

The consumers write standard SYCL: they include `<sycl/sycl.hpp>`, name `sycl::queue`,
`sycl::handler`, `sycl::event` and `sycl::half` in their own public headers, and expect every
spelling, overload and exception the SYCL 2020 specification gives them. Some of their code also
asks which implementation it is built with: sushiruntime tests `SYCL_IMPLEMENTATION_ACPP`,
`SYCL_IMPLEMENTATION_ONEAPI`, `SYCL_IMPLEMENTATION_INTEL`, `__SYCL_COMPILER_VERSION` and
`__ACPP__`.

The specification fixes what the doctrine would otherwise decide. Its headers sit under `sycl/`,
outside the `SushiSYCL/<module>/` paths of the house layout. Its names are snake_case types in
`namespace sycl`, where the house style asks for PascalCase. Its functions report failure by
throwing `sycl::exception`, where the house style lets no exception leave a public function.
Revision 13 adds the `sycl_khr_split_headers` extension, a header per area under
`sycl/khr/split_headers/`, so a source can include less than everything.

The consumers use a known part of the specification. Today they allocate with USM only and use no
image, sampler or specialization constant. The owner needs buffers and accessors as well, for
sushiruntime among others, so v0.1.0 holds them and says plainly what it leaves out.

The specification also fixes costs that every program pays, whether it needs them or not. Every
command returns an event, and sushiruntime's chain layer reads none of them. Ids are `size_t`, so 64
bits wide on the device. The implementation has to avoid both costs without changing what a consumer
writes.

## Solution

**Ruling: the SYCL surface follows the specification, and everything under it follows the house
style.** The `sycl` namespace, the `sycl/` header paths and `sycl::exception` are the
specification's; `SushiSYCL::` code below them keeps PascalCase types, statuses instead of
exceptions, and the `<SushiSYCL/<module>/...>` paths. A status becomes an exception in one place,
where the SYCL function returns. The three deviations were accepted on 2026-12-19 under the
owner's delegation: the consumers include `<sycl/sycl.hpp>`, name `sycl::` types in their public
headers and catch `sycl::exception`, so any other spelling stops them building, and the deviations
end at the SYCL surface.

**Ruling: the SYCL surface launches through the `direct` tier.** Its modules live in
`namespace SushiSYCL` and supply the launch path, the work-group primitives, the combining tree of
reductions and the typed fill kernel (page [DIRECT](DIRECT.md)). The SYCL surface adds what the
specification requires: a lock that lets threads share a `sycl::queue`, an event for every command,
out-of-order queues, `size_t` ids and exceptions. Phase 5 measures both the core launch path and
the SYCL surface against bare `cuLaunchKernel`. The layers under the tier use nested namespaces,
such as `SushiSYCL::Runtime` for the plugin interfaces of RUNTIME.

**The `sycl/` tree only forwards.** `umbrella/spec_headers` holds `<sycl/sycl.hpp>` and the
extension headers at the paths their specifications give, such as
`<sycl/ext/oneapi/experimental/graph.hpp>`. The split headers of revision 13 are phase 8. Each
header includes the house headers that declare its names and declares nothing itself. The
declarations live in modules named for what they hold, under the house include paths, inside
`namespace sycl { inline namespace sushisycl_v0 { ... } }`.

**The inline namespace is the ABI.** `sushisycl_v0` is part of every mangled SYCL name, so a binary
built against one ABI cannot link against another by accident. A breaking release renames it.
Runtime objects sit behind handles: `sycl::queue` holds an intrusive pointer to the runtime's
queue, which gives the reference semantics the specification asks for (copies share one queue) and
keeps the runtime's layout out of the consumer's binary. Exported functions carry `SUSHISYCL_API`
and everything else is hidden.

**SushiSYCL names itself and no one else.** It defines `SYCL_LANGUAGE_VERSION` as 202012,
`SYCL_IMPLEMENTATION_SUSHISYCL`, and `SUSHISYCL_VERSION_MAJOR`, `_MINOR` and `_PATCH`. It defines no
other implementation's macro, since code behind those uses that implementation's internals. A
feature-test macro of an extension, such as `SYCL_EXT_ONEAPI_GRAPH`, is defined once the whole
extension is there. Until then a macro of SushiSYCL's own, such as `SUSHISYCL_EXT_GRAPH`, stands
for the part that is there. Consumer code that branches on an implementation
gains a SushiSYCL branch in FIRST_RELEASE; code that tests an extension macro needs nothing.

**Ruling: every public header compiles in C++17, C++20, C++23 and C++26.** C++17 is the lowest mode
possible: the specification names clauses 1 to 19 of ISO/IEC 14882:2017 as the core language every
implementation has to support. Each header has one implementation, written in C++17, that uses
nothing removed or deprecated up to C++26 (`std::result_of`, `std::aligned_storage`,
`std::iterator`, `std::allocator<void>`, `volatile` compound assignments, implicit `[=]` capture of
`this` or C++20+ keywords as identifiers). Where a page says a type meets a contract, such as that
of a launch shape or of a target's intrinsics, the header checks it with a C++17 trait,
`is_launch_shape_v<T, Kernel>`, and a `static_assert`. What C++17 lacks comes from the library or
from clang: `Result<T>` of `foundation/status` holds a value or a `Status`, and `__atomic_*` and
`__builtin_bit_cast` stand for `std::atomic_ref` and `std::bit_cast`.

**Ruling: no header guard changes layout, overload sets, mangled names or inline behaviour across
language modes.** SushiSYCL's `.cpp` files compile as C++26 while consumers compile as C++17, so
toggling `requires` constraints or member layouts by `__cplusplus` would break the one-definition
rule across a program. A feature-test guard in a header may change syntax or diagnostic text only. A
feature C++17 lacks stays in the `.cpp` sources.

**Ruling: one runtime library serves every build configuration of a consumer.** On Windows the
layout of `std::string`, `std::vector` and `std::function` changes with `_ITERATOR_DEBUG_LEVEL`, and
memory from one C runtime cannot be freed by another; DPC++ ships a second library, `sycl9d.dll`,
for that reason. An exported function of SushiSYCL takes and returns only fixed-width integers,
pointers with sizes, handles and its own plain structs, and each side frees what it allocated. The
inline headers build the standard types and throw the exceptions inside the consumer's own code. A
Debug consumer, with `/MD` as the Sushi repositories pin it or with `/MDd`, links the same
`sushisycl` library as a Release one. `sy test --package` builds a consumer with `/MD`; no test
builds one with `/MDd`.

Contracts, reflection, expansion statements, `std::execution`, `std::simd`, `inplace_vector` and
`function_ref` are missing from clang 23 and MSVC STL 17.14 today and are not used; a fixed-capacity
vector of the runtime takes `inplace_vector`'s place. The four SYCL consumers stay on C++17 under
both `intel-llvm` and SushiSYCL (FIRST_RELEASE). The kernel tests compile and run in C++17 and in
C++26, one program links both against the C++26 runtime, and the device passes check their sources
in the same two modes. Nothing compiles the headers in C++20 or C++23 yet; criterion 1 of
FIRST_RELEASE asks for it.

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
  options such as a cooperative launch. The `direct` tier takes the free function and options as
  values; it keeps lambdas for the arguments.
- **intel/llvm extensions.** `sycl_ext_oneapi_enqueue_functions` submits through free functions
  without an event (RUNTIME); `launch` takes its form.
  [`sycl_ext_oneapi_free_function_kernels`](https://intel.github.io/llvm/_downloads/8d6cdd7a00e381fbfc901bab66b395c3/sycl_ext_oneapi_free_function_kernels.asciidoc)
  writes a kernel as a plain function with a parameter list; set aside, since a lambda already
  carries the arguments. `work_group_memory` ([PR 13725](https://github.com/intel/llvm/pull/13725))
  declares local memory where it is used, as `local_memory` does.
- **DPC++'s id width.**
  [`-fsycl-id-queries-fit-in-int`](https://www.intel.com/content/www/us/en/docs/dpcpp-cpp-compiler/developer-guide-reference/2025-2/fsycl-id-queries-fit-in-int.html),
  on by default, tells the compiler that SYCL id queries fit in `int` while their type stays
  `size_t`. COMPILATION phase 15 brings that assumption to SushiSYCL, which makes none today.
- **CUDA's stream-ordered allocator**
  ([driver API](https://docs.nvidia.com/cuda/cuda-driver-api/group__CUDA__MALLOC__ASYNC.html))
  allocates and frees in a stream's order, as a queue's scratch memory does (RUNTIME). The PTX
  directives `.reqntid` and `.maxntid` let `ptxas` allocate registers for a known group size.
- **C++26** ([P2996](https://wg21.link/P2996) reflection, [P2900](https://wg21.link/P2900)
  contracts, [P2300](https://wg21.link/P2300) `std::execution`, [P1928](https://wg21.link/P1928)
  `std::simd`). Reflection would let the library check that every member of a kernel object is
  device-copyable; contracts would carry the SYCL preconditions. Both are Open question 1, waiting
  for clang.

## Design

### What v0.1.0 implements

| Area | Implemented | Left out |
| --- | --- | --- |
| Platform, device, context, selectors | Every info query and aspect the consumers ask, and the rest of the specification's tables. `get_info` of a descriptor a backend cannot answer throws `errc::invalid` | The descriptors SYCL 2020 deprecated, `host_unified_memory` excepted, which sushiruntime asks |
| Queue, handler, event | Submission, `single_task`, shortcuts, `depends_on`, `host_task`, `in_order`, `enable_profiling`, `wait`, `wait_and_throw` | `ext_oneapi_discard_events` (deprecated by its vendor), `sycl::stream` |
| USM | `malloc_*`, `aligned_alloc_*`, `free`, `get_pointer_type`, `get_pointer_device`, `usm_allocator`, `memcpy`, `memset`, `fill`; `prefetch` and `mem_advise` keep their place in the order, and no backend acts on the hint | |
| Index space | `range`, `id`, `item`, `nd_range` (validating divisibility, throwing `errc::nd_range` on mismatch), `nd_item`, `group`, `sub_group`; zero-size ranges return as no-ops without launching a zero grid | Hierarchical `parallel_for_work_group`, the offset of `nd_range`, which SYCL 2020 deprecated |
| Kernel-side | `local_accessor`, `atomic_ref`, `atomic_fence`, group algorithms, `reduction`, `multi_ptr`, `address_space_cast`, `is_device_copyable` | |
| Types and math | `half` with `std::numeric_limits<half>`, `vec` with swizzles, `marray`, `bit_cast`, the math builtins and `native::` | `ext::oneapi::bfloat16`, `half_precision::`, `SYCL_DEVICE_COPYABLE` (clang 23 cannot look into a lambda's captures) |
| Errors | `exception`, `errc`, `exception_list`, `async_handler` | |
| Memory objects | `buffer` and sub-buffers, `accessor` for `target::device` and `target::host_task`, `host_accessor`, placeholders, `no_init`, `use_host_ptr`, `context_bound`, `handler::copy`, `fill` and `update_host` on accessors | Images, samplers, `property::buffer::use_mutex`, the targets and modes SYCL 2020 deprecated (`constant_buffer`, `local`, `atomic`, `discard_*`) |
| Kernel bundles | `kernel_id`, `get_kernel_id<KernelName>()`, `kernel_bundle<bundle_state::executable>`, `get_kernel_bundle<bundle_state::executable>()`, `has_kernel_bundle`, `is_compatible`, `kernel` with the questions of `info::kernel_device_specific`, and `max_num_work_groups` (EXTENSIONS) | `bundle_state::input`, `bundle_state::object`, `compile`, `link`, `build`, `use_kernel_bundle`, online compilation, specialization constants |
| Interoperation | Memory and semaphores shared with Vulkan (EXTENSIONS, page EXTERNAL_RESOURCES) | `get_native`, `make_*`, `interop_handle`, which the specification makes optional |

The left-out areas have no declarations, so a source that uses one fails to compile at the line that
names it. `SYCL_LANGUAGE_VERSION` is `202012L`, the value the specification gives for SYCL 2020.

### The handler

`handler::parallel_for` copies the launch argument into storage inside the handler, sized to the
largest parameter a target takes, and `submit` issues the command when the command-group function
returns. A `depends_on` or `require` written after the kernel therefore counts, and the kernel
object outlives the statement that made it. The kernel shortcuts of a queue have no command-group
function and issue the kernel object in place.

### Kernels by name

`sycl::get_kernel_id<T>()` may stand in another source than the launch, so the compiler cannot
resolve it. Each launch through a queue therefore makes one object with static storage, whose
constructor puts the name and the `KernelSlot` into the runtime's list when the binary loads. Its
cost is one constructor call per kernel at the start and one string in the binary; a launch does not
touch it. A kernel without a name is listed under the type the program gave, which `UserKernel`
finds inside a reduction. Kernels of the direct tier are not listed, since it has no names of SYCL.

The device image names kernels too, and could have been searched instead. It holds the symbol of the
launch argument's type for an unnamed kernel, and a program that runs on the CPU alone has no image.

### Buffers and accessors

`api/buffers` and `api/accessors` hold the specification's types over the region map of
`api/shared_buffer`, which decides order, transfers and release (page BUFFERS). The map names a
command by its queue and ticket, so it is in this tier and the runtime knows no buffer. An accessor
made with a handler stores the address of the buffer's copy in the queue's memory, the access range,
the buffer's range and the offset. It is trivially copyable, so a kernel that captures one passes
the same compile-time check as a kernel that captures a pointer, and a one-dimensional access is one
addition and one load. A `sycl::buffer` holds a counted handle, as `sycl::queue` does; its last copy
runs the release rules. The queue takes placeholders in its own copy and fill shortcuts and requires
them itself.

A reduction over a buffer takes the address its accessor holds and joins the pointer form. A command
with an accessor cannot be recorded into a graph in v0.1.0 (GRAPH). Images and samplers stay out,
since no consumer uses one and they need texture objects from every backend.

### Events

**A SYCL event records no backend marker until it is used.** An event of an in-order queue is a
value: the queue's handle and the command's sequence number, with no pooled object behind it. If
`event.seq <= queue.completed()`, waits and queries return immediately without touching the ring or
stream. Otherwise, the backend marker is recorded the first time the event is waited on, queried or
named as a dependency, through the queue's `mark()`, and kept in a fixed ring keyed by sequence
number, which the queue's one lock guards too. If an uncompleted event's entry was evicted from the
ring, lookup falls back to the oldest surviving marker with sequence at least `event.seq`, or
records a fresh mark.

**A lane keeps a mark before each point of the host it is put behind.** Before `after` holds a lane
(RUNTIME), the lane records a mark behind its last command and keeps it until that command has
ended. An event of an earlier command uses that mark instead of a new one behind the host's point,
so a kernel never seems to wait for a later `host_task`, and a wait for it gives no false
`SelfWait`. For other GPU commands, a
later marker waits for at least the target command and cannot form a cycle, though in multi-queue
double-buffering it can serialize prefetch behind compute (Open question 2). A submission records
the markers of the other queues' events it depends on before it takes its own queue's lock, holding
one queue's lock at a time, so two threads whose queues depend on each other cannot block each
other.

**The event owns the times of its command.** A queue with `enable_profiling` marks each command
before and after it, and a host task reads the clock around its work (BACKENDS). The event holds a
share of these notes, so they are freed with the last copy of the event, and the queue keeps no list
that grows. A queue without the property tests one flag for each command and pays nothing else.

**Letting go of a queue blocks nobody.** A SYCL queue lives as long as a copy or an event of it. The
last one hands it to the process's list of retired queues, which destroys it once its commands have
ended, at once or when another queue is made or let go. The end of the program waits for no queue.

### Out-of-order queues

An out-of-order `sycl::queue` owns four `InOrderQueue` lanes and the name of its last barrier. A
command without dependencies picks the next unheld lane among the four. When host tasks hold all of
them it takes a lane the queue adds then and keeps, since a held lane could make a host task wait
for itself; a queue has as many streams as commands ever waited for host tasks at once. A command
with dependencies takes the lane of the newest one, unless that lane is held and has a later
command, and runs `after` the marks of the others, so a chain of commands stays in one lane and
records no marker. A `host_task` on an out-of-order queue takes no lane: it runs behind the marks of
its dependencies and of the last barrier, and the queue keeps the mark of its end by the number of
its submission, so an independent GPU command never waits for it.

`ext_oneapi_submit_barrier()` puts an empty command into one lane, behind marks of all the others
and of the host tasks; with a list of events, behind those alone. The queue counts its barriers, and
a lane whose number is behind goes behind the last one before it takes its next command, so a
barrier costs each lane one wait. Commands behind a barrier that waits for a host task share the
four lanes: the barrier is all they wait for, so none of them can hold another back that a host task
needs. A buffer's own copies go beside the barriers, since a host task before the barrier may wait
for them.

### Failures

A synchronous failure becomes a `sycl::exception` with its `errc` where the SYCL function returns,
and the queue takes the next command as if the refused one had never been given. An asynchronous
one, a kernel fault, is taken from every lane and host task of the queue at `wait_and_throw` or
`throw_asynchronous`, which wait for nothing more to find it, and the queue runs commands again. A
device-fatal failure stays with every queue of the device (RUNTIME). The list goes to the
`async_handler` of the queue, else of its context; without one the default logs FATAL and ends the
program. A failure nobody asked for by the time the queue ends is one ERROR line. A SYCL host task
runs inside a wrapper of the program that keeps what it throws, since no exception passes between
two C++ runtimes, and the program puts it first in the next list. For the queue the task succeeded,
so the commands after it run: the specification calls its event complete once the callable has
returned.

### Reductions

`parallel_for(range_or_nd_range, reduction(ptr, op), ..., kernel)` is one launch for every type and
operator. The work-items of a group combine through the group's `reduce`, and the groups meet in the
tree of `direct/combining_tree`: up to 32 groups count themselves at a node, and the last of them
goes on with the node's values, so none waits. The last group of all writes the variables. This
replaces a choice between one atomic per group and a second kernel over scratch slots. The tree
compiles and launches one kernel, needs no atomic operation on the variable, which a GPU lacks for
host memory, and combines in the order of the groups, so a floating-point sum repeats bit for bit.

Over a `range`, the device's facts `range_group_size` and `range_group_count` cut the range; the
host takes groups of one work-item that loops over its part. The tree's memory belongs to the
queue's lane (`QueueScratch`) or, in a recorded graph, to the graph's `GraphScratch` (GRAPH). An
empty range still launches one group, which writes the identity when `initialize_to_identity` asks
for it.

A reduction over a `sycl::span<T, N>` is `N` such reductions in the same launch. Each work-item
holds `N` partial values, as DPC++ does, and a group exchanges them in parts of 256 bytes, since
local memory is scarce: one exchange takes that much for each sub-group. `sycl::span` is a class of
its own in every mode rather than an alias of `std::span` from C++20 on, so a function that takes
one has the same name in objects of both modes.

### Modules

| Module | Tier | Owns |
| --- | --- | --- |
| `umbrella/spec_headers` | umbrella | The `sycl/` tree: forwarding headers only |
| `api/feature_macros` | api | The language and implementation macros |
| `foundation/version` | foundation | The version numbers of the library, in its headers and as built |
| `api/library_boundary` | api | Internal: what keeps an exception from leaving an exported function |
| `api/exceptions` | api | `exception`, `errc`, `exception_list`, `async_handler`, the status-to-exception boundary |
| `api/properties` | api | `property_list` and the property traits |
| `api/devices` | api | `platform`, `device`, `context`, selectors, info descriptors, aspects, `backend` |
| `api/kernel_bundles` | api | `kernel_id`, `get_kernel_id`, `kernel_bundle<bundle_state::executable>`, `get_kernel_bundle`, `kernel` |
| `api/event_tickets` | api | The plain structs in which a program and the library name queues and commands |
| `api/shared_queue` | api | Internal: the queue behind `sycl::queue`, its lanes, lazy markers, failures and end |
| `api/events` | api | `event` values |
| `api/queues` | api | `queue`, `handler`, the queue properties, the calls that give commands to the library |
| `api/usm_allocation` | api | The USM functions and `usm_allocator` |
| `api/access_modes` | api | The access modes, targets and tags, `no_init`, the declarations of the accessors |
| `api/buffer_requests` | api | The plain structs in which a program and the library talk about buffers |
| `api/shared_buffer` | api | Internal: the region map, the copies per memory, host access and release |
| `api/buffers` | api | `buffer`, sub-buffers, `buffer_allocator`, the buffer properties and the list of a command's accesses |
| `api/accessors` | api | `accessor`, `host_accessor` and their iterators |
| `api/item_shapes` | api | The launch shapes of `range`, `nd_range` and `single_task` |
| `api/index_space` | api | `range`, `id`, `item`, `nd_range`, `nd_item`, `group`, `sub_group` over `direct/work_groups` |
| `api/vector_types` | api | `half`, `vec`, `marray`, `bit_cast` |
| `api/memory_spaces` | api | `multi_ptr`, `address_space_cast`, `local_accessor`, `group_local_memory` |
| `api/atomics` | api | `atomic_ref`, `atomic_fence`, memory orders, scopes and address spaces |
| `api/group_algorithms` | api | Barriers, broadcast, reductions, scans, shifts, permutes, predicates |
| `api/math` | api | The math builtins of numbers, vectors and math arrays over `device/device_math` |
| `api/device_copyable` | api | `is_device_copyable` |
| `api/span` | api | `span` and `dynamic_extent` |
| `api/reduction` | api | `reduction`, `reducer` and the kernels that run a kernel with its reducers |

`direct/kernel_entry` holds the `sycl_kernel_entry_point` function and the `sycl_kernel_launch`
template of COMPILATION, the one place where the front end's contract meets the runtime;
`api/queues` launches through `direct/launch`, with the shapes of `api/item_shapes`. `backend` is an
enumeration over a 32-bit value that each plugin supplies. It names `opencl`,
`ext_oneapi_level_zero`, `ext_oneapi_cuda` and `ext_oneapi_hip`, the names consumer code already
switches on, and `ext_sushisycl_host`. A new plugin works without a name there, and giving it one is
an addition to the API.

The modules of the `direct` tier, between `compiler` and `api` (page [DIRECT](DIRECT.md)):

| Module | Tier | Owns |
| --- | --- | --- |
| `direct/commands` | direct | The contracts of a receiver, a shape and an option, `LaunchRequest`, `ScratchRequest`, `RangeDivision` |
| `direct/memory_commands` | direct | `fill` and `FillKernel` |
| `direct/work_groups` | direct | `WorkGroup`, `SubGroup`, `barrier`, `local_memory` and the group algorithms |
| `direct/launch_shapes` | direct | `Range64`, `Index64`, `PlaceShape`, and the conversion of a one-dimensional index to a number |
| `direct/combining_tree` | direct | The tree in which the groups of a kernel combine a value each |
| `direct/launch_options` | direct | `DynamicLocal`, `KernelScratch` and `Cooperative` |
| `direct/kernel_entry` | direct | `LaunchArgument`, the `sycl_kernel_entry_point` function and `sycl_kernel_launch` |
| `direct/launch` | direct | `launch` |

The same-tier edges, which join the tier's list with the modules: `memory_commands` on `commands`,
`launch_shapes` and `launch`; `launch_shapes`, `combining_tree` and `kernel_entry` on `commands`;
`launch_options` on `commands` and `kernel_entry`; `launch` on `commands`, whose trait stands for an
option, and `kernel_entry`.
`api/group_algorithms` and `api/reduction` build on `direct/work_groups`, and `api/queues` forwards
launches and fills to `direct/launch` and `direct/memory_commands`.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | Core launch and work-group layer (`commands`, `launch_shapes`, `launch_options`, `kernel_entry`, `launch`, `work_groups`, `memory_commands`), single-implementation C++17–C++26 | verified |
| 2 | SYCL devices, executable kernel bundles, queues, out-of-order lanes, events, handler, exceptions and USM: a USM kernel runs end to end in C++17, C++26 and C++17-to-C++26 link mode | verified |
| 3 | SYCL kernel-side interface: index space, `local_accessor`, atomics, group algorithms, vector types, `half` with `numeric_limits`, math and `is_device_copyable` | verified |
| 4 | SYCL reductions over `range` and `nd_range`: several in one kernel, any operator, empty ranges | verified |
| 5 | Launch benchmark: core launch path and SYCL `parallel_for` / `enqueue_functions` measured against bare `cuLaunchKernel` (page DIRECT). Its numbers are recorded nowhere yet | built |
| 6 | SYCL buffers, accessors, host accessors, explicit copies and buffer reductions | verified |
| 7 | `sycl::span`, and reductions over an array of variables | verified |
| 8 | The split headers of revision 13 under `sycl/khr/split_headers/` | planned |

## Open questions

1. When clang ships reflection and contracts, which checks move to them? The first candidate is
   a kernel object's members: each device-copyable, and none a reference, which today passes every
   check and faults on the GPU (page DIRECT).
2. Does the lazy marker pay across both single-queue and multi-queue workloads? Nothing has compared
   eager with lazy markers yet. The comparison takes both sushiruntime's `chain` rows (skipping
   `cuEventRecord`) and a two-queue double-buffered copy/compute pipeline (testing whether lazy
   markers serialise prefetch behind compute).
3. Four in-order lanes for an out-of-order SYCL queue is a guess. A measurement with the consumers'
   out-of-order queues decides, and tells how many lanes their host tasks add.
