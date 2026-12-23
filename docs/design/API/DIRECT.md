# Direct

The direct interface is SushiSYCL's own programming interface, and the SYCL surface is built on its
core layer (API, Solution, which also lists what its types state). Its names sit in
`namespace SushiSYCL`, its headers under `<SushiSYCL/<module>/...>`, and its modules in the
`direct` tier. The two interfaces share one launch path, and one program can use both on one
device.

The whole interface is written once in C++17 and compiles unchanged in every mode from C++17 to
C++26 (API, Solution). `as_mdspan` alone needs C++23. The core layer, the launch, work-group and
memory-command modules of API phase 1, comes with v0.1.0, because `<sycl/sycl.hpp>` builds on it.
The types this page adds beyond that layer (`Device`, `Queue`, `Mark`, the arrays,
`transform_reduce`, `run_on_host`, the graph types and `QueueLease`) come in API phase 6, after
v0.1.0.

## One program in both interfaces

SAXPY over USM in SYCL 2020:

```cpp
sycl::queue queue{sycl::gpu_selector_v, sycl::property::queue::in_order{}};
float* x = sycl::malloc_device<float>(n, queue);
float* y = sycl::malloc_device<float>(n, queue);
queue.memcpy(x, host_x.data(), n * sizeof(float));
queue.memcpy(y, host_y.data(), n * sizeof(float));
queue.parallel_for(sycl::range<1>{n}, [=](sycl::id<1> i)
{
    y[i] = a * x[i] + y[i];
});
queue.memcpy(host_y.data(), y, n * sizeof(float));
queue.wait_and_throw();
sycl::free(x, queue);
sycl::free(y, queue);
```

The same program in the direct interface:

```cpp
SushiSYCL::Status saxpy(float a, std::span<const float> host_x, std::span<float> host_y)
{
    using namespace SushiSYCL;
    Queue queue;
    DeviceArray<float> x{queue, host_x.size()};
    DeviceArray<float> y{queue, host_y.size()};
    copy(queue, host_x, x);
    copy(queue, host_y, y);
    launch(queue, Range{host_x.size()}, [x = x.span(), y = y.span(), a](Index<1> i)
    {
        y[i] = a * x[i] + y[i];
    });
    copy(queue, y, host_y);
    return queue.finish();
}
```

The example takes `std::span`, which starts at C++20; a C++17 program passes its vectors or arrays
to the same `copy`. The SYCL version leaves six things to the reader. Without `in_order{}` its queue
is out of order, and the kernel may run before the copies finish. Any line may throw, and a kernel
fault arrives later through `wait_and_throw`. `memcpy` counts bytes and learns its direction from
the pointers at run time. `x` and `y` leak on an early return. Each command returns an event that
nobody reads. `id<1>` is 64 bits wide in the kernel.

The direct version names each of the six. The queue is in order because no other kind exists. One
`Status` comes back, from `finish()`. `copy` takes typed ranges, so the types give the direction and
the element count. The arrays free themselves in the queue's order. No command returns an event,
and `Index<1>` is 32 bits wide.

## Devices and queues

`devices()` returns the devices the runtime found, after `SY_DEVICE_FILTER`, GPUs first, as a
`HostSpan<const Device>`. A `Device` holds its position in that list, the index the kernel slots
use (COMPILATION), so it takes four bytes and compares by value. `find_device(DeviceKind::Gpu)`
returns the first device of a kind as a `std::optional<Device>`. `device.kind()` and `device.name()`
always answer. Every other query is typed: `device.query<LocalMemoryBytes>()` returns a
`Result<std::uint64_t>`, read through the keys of `runtime/device_info` and of the runtime modules
that add keys (EXTENSIONS). A `Result<T>` holds a value or a `Status`, with the members of
`std::expected` (`has_value`, `value`, `error`), and never holds `Ok` as its error.

A `Queue` is an in-order lane on one device, made as `Queue{device}`, or as `Queue{}` for the first
device of the list. No out-of-order queue exists. A program gets concurrency from more queues,
ordered by marks, as with CUDA streams and Kokkos execution space instances.
`Queue{device, {.timed = true}}` stamps each mark with a time.

A queue has one owner. It moves and does not copy (the error says "a queue has one owner: move it or
pass a reference"), and one thread at a time calls it, as one thread at a time uses a `std::vector`.
A `Queue` is a handle to the runtime's `InOrderQueue` on the heap, whose count the queue's arrays,
its marks and the host-task thread also hold, so moving a queue leaves them valid, and an array that
outlives its queue still frees through it. Destroying a `Queue` waits for its commands, then drops
its count.

One owner takes the lock off the launch path. While nothing holds the queue, an issue does one
acquire load of the queue's held flag and calls the backend. While a host task or a held mark holds
it, an issue takes the lock of the queue's FIFO, reads the flag again under it, and joins the FIFO
(RUNTIME).

## Order: marks

`Mark ready = upload.mark();` names the point after every command submitted to `upload` so far, and
records the backend marker there, one `cuEventRecord`. `compute.after(ready);` runs every command
submitted to `compute` from then on after that point, without blocking the host. The host waits
with `queue.finish()`, which drains the queue, or with `ready.wait()`, which returns the `Status` of
the commands before the mark; `ready.is_reached()` asks without waiting. On a timed queue,
`elapsed(from, to)` returns the device time between two marks of that queue as
`Result<std::chrono::nanoseconds>`; marks of two queues, or of an untimed one, are a
broken precondition.

A program that never orders one queue after another records no marker. The SYCL surface records
the markers of its events lazily (API); a direct queue keeps no ring of markers.

A mark taken while the queue is held behind a host task is recorded when the held commands are
issued, and a queue told to run after such a mark holds its own commands until then (RUNTIME).

## Failures

A failure is a `Status`, with the codes RUNTIME lists, and it is one of two kinds.

A recoverable failure belongs to one queue: an allocation that finds no memory, a stream that cannot
be created, a host command that fails. The queue keeps the first one and skips the commands
submitted once it is known, since each command of an in-order queue builds on the ones before it.
Frees and mark records are never skipped, so no memory leaks and no other queue waits forever.
`finish()` waits, returns the failure, and starts the queue afresh.

A device-fatal failure, a kernel fault or a lost device, breaks the CUDA context that the device's
queues share. Every queue of the device reports it from then on, and `finish()` does not clear it:
the device is unusable for the rest of the process, since resetting the context would destroy every
allocation on it. Under both kinds, the commands a queue had issued before the failure was known
run or fail on the device; only later submissions are skipped.

Failures follow marks. Each run of a queue, from one `finish()` to the next, has a failure cell that
the queue writes once, atomically, with the run's first failure, and never clears; `finish()` starts
a new cell. A mark holds the cell of the run it was taken in. A queue that ran after the mark reads
that cell at its own `finish()`, without touching the other queue and without losing the failure to
the other queue's `finish()`, so a pipeline of queues answers from the `finish()` of its last queue.

`status()` returns the failure known so far without waiting. Every failure leaves through
`status()`, `finish()` or `Mark::wait()`, and all three are `[[nodiscard]]`. Each failure is logged
once, with its values, where it is made.

Constructors fail the same way. A `Queue{device}` whose stream cannot be created, and a
`DeviceArray<float>{queue, n}` that finds no memory, put the failure into the queue. An array whose
allocation failed holds no memory and its `span()` is empty; the commands that would use it are
skipped while the failure stands. Using it after `finish()` has reported the failure is a bug, which
`copy` and `fill` stop at and which a kernel turns into a device fault.

A broken precondition is a bug, and the program stops at it with one line (`SY_VERIFY`): ranges of
different sizes given to `copy`, a `Range` of 2^32 elements or more, a static group size larger than
the device runs, a wait from a host task on itself, a graph run on another device than the one it
was built for. The interface throws nothing.

## Memory

An array owns memory of one space. `DeviceArray<T>`, `HostArray<T>` and `SharedArray<T>` are
`Array<T, DeviceMemory>`, `Array<T, HostMemory>` and `Array<T, SharedMemory>`. A memory space is a
type that models the `MemorySpace` concept: it allocates and frees through the context and says
which views it gives. A new kind of memory, such as the imported external memory of EXTENSIONS,
adds a space and edits no array. Arrays move and do not copy; from C++26 on, the error for a copy
says "an array has one owner: move it, or pass x.span() to a kernel".

| Space | Allocated | Freed | Views |
| --- | --- | --- | --- |
| `DeviceMemory` | In the queue's order through `OrderedMemoryCapability` (`cuMemAllocAsync`); else `cuMemAlloc` at construction | In the queue's order (`cuMemFreeAsync`); else deferred | `DeviceSpan<T>` |
| `HostMemory` | `cuMemHostAlloc` at construction | Deferred | `HostSpan<T>` and `DeviceSpan<T>` of the same memory |
| `SharedMemory` | `cuMemAllocManaged` at construction | Deferred | `HostSpan<T>` and `DeviceSpan<T>` of the same memory |

A deferred free records a mark on the array's queue when the array is destroyed and joins the
context's list of deferred frees. The list frees an entry once its mark is reached, and it is read
at every `finish()` of a queue of the context and before every allocation on it.
`OrderedMemoryCapability` is declared in `runtime/usm`; the runtime asks the context for it and
uses the deferred free where it is missing (RUNTIME).

A kernel never sees an array. Device memory enters a kernel as a `DeviceSpan<T>`: a pointer and a
size, trivially copyable. Its `operator[]` is `const` and returns `T&`, as `std::span`'s does, so a
kernel whose lambda is `const` can still write through it, and `Index<1>` converts to the
`std::uint32_t` it takes. A `HostSpan<T>` is the same pair for memory the host reads. It has `data`,
`size`, `begin` and `end`, so a range loop runs over it and C++20 makes a `std::span` from it.

`copy(queue, from, to)` and `fill(queue, to, value)` live in `direct/memory_commands`. `copy` takes
a host range, anything contiguous that `std::data` and `std::size` accept, and a device range, a
`DeviceSpan` or an array, in either order, or two device ranges; the order of the arguments gives
the direction. It counts elements, never bytes, and verifies that the two sizes match. A copy
between the device and pageable host memory keeps the driver's rules: towards the device it returns
once the host data is staged, and towards the host it returns once the copy has finished ([API
synchronization behavior](https://docs.nvidia.com/cuda/cuda-runtime-api/api-sync-behavior.html)).
While the queue is held behind a host task, a copy joins the FIFO and returns at once, and its host
memory has to stay alive until the queue passes it. A copy to or from a `HostArray` returns at once.

An array must outlive every use. Before an array is destroyed, its queue runs after a mark of every
other queue that used it, which is the rule CUDA states for `cuMemFreeAsync` ([stream-ordered
allocator](https://docs.nvidia.com/cuda/cuda-driver-api/group__CUDA__MALLOC__ASYNC.html)). An array
a graph names lives as long as every `Executable` built from that graph. The runtime does not track
uses (API, Open question 3).

The destructor frees through the queue's command path, so while a host task holds the queue the
free joins the FIFO behind the held kernels and never reaches the stream before them (RUNTIME). A
`Queue` has one calling thread and no lock, so an array whose queue is still alive is destroyed on
that thread, which a debug build checks with `SY_VERIFY`; once the queue is gone, any thread may
destroy it.

`fill` writes 1-, 2- and 4-byte values with the stream's set operation and every larger type with
`FillKernel<T>`, a kernel template of `direct/memory_commands` that the consumer's own passes
compile for each of its targets. The runtime therefore holds no device code, and a target without a
PTX fallback, such as AMD's, gets native code for the fill as for any other kernel (RUNTIME).

`as_mdspan(span, rows, cols)` returns a `std::mdspan` over a `DeviceSpan`, with `std::uint32_t`
extents, `std::layout_right` and an accessor that marks device memory, so a kernel writes
`a[r, c]`. An MSVC STL maintainer states that `<mdspan>` shipped in Visual Studio 17.9, and
`a[r, c]` needs the compiler's multidimensional subscript, which clang has. The function sits in
`as_mdspan.hpp`, a header no other header includes, which checks `__cpp_lib_mdspan` and stops the
compile with one line where the language mode or the library lacks it. API
phase 6 compiles `a[r, c]` on both standard libraries and compares the field offsets of the view
between the MSVC host pass and the NVPTX pass; if they differ, the module wraps the accessor in a
standard-layout type of its own.

## Kernels

`launch(queue, shape, kernel, options...)` runs `kernel` once for each index of `shape`. A shape
models the `LaunchShape` concept of `direct/commands`: it gives the grid, the group size, and the
item a work-item's kernel receives, built from the target's intrinsics. The entry point calls
nothing else, so the SYCL surface's `range` and `nd_range` adapters model the concept as well, and
the entry point never names a SYCL type.

`Range{n}`, `Range{rows, cols}` and `Range{d0, d1, d2}` are the shapes without work-groups, and
their kernels take an `Index<N>`. The constructor takes `std::size_t` sizes, a deduction guide gives
`Range<N>` from their count, and `SY_VERIFY` checks that the whole range has fewer than 2^32
elements. Launching a range with any zero dimension returns immediately as a no-op without calling
the backend with a zero grid. `Range64<N>` takes `std::uint64_t` sizes and gives an `Index64<N>`,
for a range of 2^32 elements or more; because CUDA caps `gridDim.x` at `2^31 - 1`, `Range64`'s
entry point caps the launched grid at the device's `maxGridSize.x` and strides across the remaining
indices. The runtime picks the group size and rounds the grid
up, and the entry point skips the indices past the end, so the body runs exactly once for each index
and needs no bounds check. The last dimension varies fastest, as in C arrays, `std::layout_right`
and SYCL. `auto [row, col] = i;` unpacks an index.

`Index<N>` holds `std::uint32_t` values. An index takes one register instead of two, and
arithmetic on it, division and remainder included, runs at 32 bits. DPC++ assumes that SYCL ids
fit in `int` (`-fsycl-id-queries-fit-in-int`, on by default) while their type stays `size_t`; the
direct interface makes the width the type. API phase 7 measures what the width costs.

`range.in_groups<16, 16>()` adds work-groups of a size fixed at compile time, `GroupSize<16, 16>`,
and `range.in_groups(16, 16)` work-groups of a size chosen at run time,
`GroupSize<K_DYNAMIC, K_DYNAMIC>`; a group size of another rank than the range's does not compile.
The kernel takes a `GroupItem<N, Size>`, which answers `global()`, `local()` and `group_index()` as
`Index<N>`, and `is_inside()`, `group()` and `sub_group()`. The grid is rounded up here too. Every
work-item of a group has to reach the group's barriers, so the body runs for the indices past the
end as well and asks `is_inside()` before it touches memory.

On CUDA the last dimension maps to `x`. The slower dimensions map to `y` and `z` while the grid
stays within CUDA's 65535 groups in each; a larger grid folds them into `x`, and the entry point
recovers them with one 32-bit division per work-item, selected by a flag in the launch argument
that every work-item reads alike.

A static group size reaches the backend as the kernel's required size, `.reqntid` in PTX
([performance-tuning
directives](https://docs.nvidia.com/cuda/parallel-thread-execution/#performance-tuning-directives)),
which lets `ptxas` assume the block size, and it sizes the kernel's local arrays at compile time.
COMPILATION's page CODE_GENERATION says how the size gets there.

The launch passes one parameter by value, a `LaunchArgument<Shape, Kernel>` holding the shape and
kernel object (RUNTIME). Both passes verify `std::is_trivially_copyable_v` or
`sycl::is_device_copyable_v`. The parameter-size check
(`sizeof(LaunchArgument) <= CurrentTarget::K_MAX_KERNEL_PARAM_BYTES`) runs inside the
`sycl_kernel_entry_point` body during the device pass, where `CurrentTarget` is the real GPU
target, naming the limit broken. For an unnamed direct or SYCL kernel, `LaunchArgument<Shape,
Kernel>` is the entry point's kernel name (`__builtin_sycl_unique_stable_name`); for a named SYCL
kernel (`parallel_for<class Step>`), `Step` itself is passed to `sycl_kernel_entry_point(Step)` so
its stable name matches `sycl::get_kernel_id<Step>()` (COMPILATION).

A kernel captures by value. A lambda that captures by reference passes every check the interface
can make without reflection and runs on the host target, then reads host stack addresses on the GPU
and faults there. API Open question 1 names this as the first check reflection takes over.

Options follow the kernel. `DynamicLocal<float>{count}` gives each group `count` floats of local
memory sized at launch. `Cooperative{}` asks for a launch whose groups are all resident at once.
Each option is a type that writes its part of the launch: a field of the command, such as the local
memory size, or the capability that performs the launch, `CooperativeLaunchCapability` of
EXTENSIONS for `Cooperative{}`. A new option adds its type; a new kind of launch also adds a
capability, which the plugins able to run it implement. `Command`, `Stream` and the options already
written stay as they are.

### Inside a group

`barrier(item.group())` synchronises the group. `local_memory<float[16][17]>(item.group())` returns
a reference to an array in the group's local memory. Every call has an array of its own, inside a
helper as well, through `static_local<Size, Align>()` (DEVICE_LIBRARY).
`dynamic_local<float>(item.group())` returns the `LocalSpan<float>` sized by `DynamicLocal`.

`item.sub_group()` returns a `SubGroup`. On targets with a fixed wave size
(`CurrentTarget::K_DEFAULT_SUB_GROUP_SIZE != 0`: 32 on NVPTX, RDNA and host) or when a kernel
requests `sub_group_size<N>`, `SubGroup::K_SIZE` is a compile-time constant; on driver-chosen
targets such as Intel SPIR-V, `sub_group.size()` queries the target and reductions unroll with
`if constexpr` whenever static. Group algorithms (`reduce`, `inclusive_scan`, `exclusive_scan`,
`broadcast`, `any_of`, `all_of`, plus sub-group `shuffle`, `shift_left`, `shift_right`) are free
functions over `WorkGroup` or `SubGroup`, unrolled at compile time for static group sizes. SYCL's
group algorithms forward to these.

A kernel body uses SYCL's kernel-side types and functions as they are: `sycl::half`, `sycl::vec`,
`sycl::atomic_ref` and the math builtins. The direct interface adds no second family of them.

## Reductions

`transform_reduce(queue, range, into, op, kernel)` runs `kernel` for each index of `range`, combines
the values it returns with `op`, and writes the result to `into`, a `DeviceSpan<T>` of one element,
in place of what it held:

```cpp
DeviceSpan<const float> x = xs.span();
DeviceSpan<const float> y = ys.span();
DeviceSpan<float> dot = result.span();
transform_reduce(queue, Range{n}, dot, std::plus<>{}, [=](Index<1> i)
{
    return x[i] * y[i];
});
```

The name and the order of the arguments are those of `std::transform_reduce`. `std::plus<>`,
`std::multiplies<>`, `std::bit_and<>`, `std::bit_or<>`, `std::bit_xor<>`, `Minimum` and `Maximum`
carry their identities. Another operator takes its identity after the operator:
`transform_reduce(queue, range, into, op, identity, kernel)`.

The command writes the identity into `into` first. Each group combines its values with the group
`reduce`, then adds its result to `into`: with one atomic when the type and operator have a native
atomic, and otherwise by writing it to a scratch slot that a second kernel combines. The choice is
made at compile time. The scratch slots, one per group, come from a buffer the queue keeps and
grows when a launch needs more, so a steady loop allocates nothing. An atomic add of floating-point
values combines the groups in the order they finish, which changes between runs, so a test of a
floating-point reduction compares with a tolerance derived from the operation and the count.

## Host commands

`run_on_host(queue, task)` runs `task` on a host-task thread in the queue's order, and the commands
submitted after it wait until it returns (RUNTIME). The task returns `void` or a `Status`, and a
failure becomes the queue's. An exception that leaves the task is caught at the thread's edge,
logged, and becomes `Status::HostTaskFailed`. A task that waits on its own queue, or on a queue or
mark held behind it through any chain of marks, would wait for itself; the runtime refuses it with
`Status::SelfWait`, which the direct interface treats as a broken precondition.

## Graphs

`Graph{device, function, arguments...}` records a function that takes a `Recorder` in place of a
queue, and `run(queue, executable)` launches the result. The page
[DIRECT_RECORDING](DIRECT_RECORDING.md) holds recording, lanes and updates.

## Sharing a queue with SYCL code

`lease(sycl_queue)`, in `api/direct_lease`, returns a `QueueLease` that holds the SYCL queue's lock
for as long as it lives. The lease does not move, models `Commands`, and offers `mark()`, `after()`,
`status()` and `finish()`, with no way to take the direct queue out from under the SYCL queue. A
consumer can move one hot loop to the direct interface and leave the rest in SYCL. Only an in-order
SYCL queue can be leased.

Before `lease` returns, it records one marker after everything the SYCL queue has issued. That one
marker serves every event the queue gave out, so while the lease holds the lock no event of the
queue needs one recorded, and a wait on such an event, from the lease's thread or another, takes
only the lock of the ring of markers (API). The thread that holds a lease uses no `sycl::buffer`
until the lease ends (RUNTIME, page BUFFERS). USM is shared as well: `DeviceSpan<T>{pointer, size}`
wraps a SYCL USM pointer, and `span().data()` of an array is a pointer SYCL accepts.

## What a launch costs

| Step | Direct `launch` | SYCL `parallel_for` |
| --- | --- | --- |
| Queue lock | None: one owner | The SYCL queue's mutex |
| Command record | On the stack | On the stack, through the handler |
| Held-flag check | One acquire load | One acquire load |
| Current CUDA context | One `cuCtxGetCurrent` TLS check (immune to external raw CUDA context changes) | One `cuCtxGetCurrent` TLS check |
| Calls into the plugin | Two virtual calls | Two virtual calls |
| Kernel handle | One atomic load of the inline 16-device slot; first launch resolves under the registry's lock (RUNTIME) | The same |
| Event | None | A value, and one atomic increment of the queue's count |
| Index width in the kernel | 32 bits | 64 bits, assumed to fit in `int` |
| Group size | Static or dynamic | Dynamic |

Both end in the same `cuLaunchKernel`. The spike of FIRST_RELEASE measured a model of these steps;
API phase 5, inside v0.1.0, launches empty kernels through a bare `cuLaunchKernel` loop, the core
launch path and the SYCL surface on one stream. API phase 7 measures the rest for the public
interface: a kernel that divides its index by a row length, at both index widths; a tiled matrix
kernel with a static and a dynamic group size; and the compile of the SAXPY above against the SYCL
one, since a direct source includes only the modules it names and `<sycl/sycl.hpp>` includes the
whole surface.

## Set aside

- **An out-of-order direct queue.** In-order queues and marks express a dependency graph as wide as
  the number of queues the program makes, each edge written once. The out-of-order SYCL queue is
  built from four of them, so a wider graph of its commands runs partly serialised (API, Open
  question 8).
- **An event for every command.** An event nobody reads still costs an atomic count and, in SYCL,
  the lazy-marker bookkeeping. The direct interface records a mark when the program asks for one.
- **Commands as members**, such as `queue.launch(...)`, the form of SYCL's shortcuts. Every new
  command would edit `Queue`, and `Recorder` and `QueueLease` would need the same members again.
  Free functions over the `Commands` concept take a new command as a new function. CCCL's
  `cuda::launch(stream, config, kernel, args...)` has the same form.
- **Kernel parameter lists**, the form of CUDA kernels and of SYCL's free function kernels. A
  lambda's captures already carry the arguments, and a functor already names a kernel that is
  reused; a parameter list would be a second way to say the same thing.
- **Shared ownership of memory**, as Kokkos Views count references. A span costs nothing to copy
  into a kernel, and one owner says who frees.
- **Senders and receivers** (`std::execution`). The toolchain lacks them (API); a `Queue` that
  models a scheduler is API's Open question 2.
