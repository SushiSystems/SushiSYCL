# Direct

The `direct` tier is what the SYCL surface launches through: the contracts of a launch, the launch
path, what the work-items of a group do together, and the kernel that fills memory. Its names sit in
`namespace SushiSYCL` and its headers under `<SushiSYCL/<module>/...>`. Programs include
`<sycl/sycl.hpp>`; the tier serves `api` and the extensions, and a kernel never names it. It is
written once in C++17 and compiles unchanged in every mode up to C++26 (API, Solution).

## The launch

`launch<Name>(commands, shape, kernel, options...)` runs `kernel` once for each work-item of
`shape`. Each of its arguments meets a contract of `direct/commands`, checked by a C++17 trait, so a
new receiver, index space or option adds a type and changes nothing in `direct/launch`:

| Argument | Contract |
| --- | --- |
| `commands` | `is_commands_v`: takes a `LaunchRequest` and sets memory to a value of 1, 2 or 4 bytes |
| `shape` | `is_launch_shape_v`: gives the number of work-items, the group size, the number of groups or the indices a work-item's number stands for, and the index a kernel receives, built from a work-item's place |
| `options` | `is_launch_option_v`: writes its part of the `LaunchRequest` |

The entry point calls only the shape, so it never names a SYCL type: the shapes of
`api/item_shapes` turn a `range` and an `nd_range` into sizes, and a place into an `item` or an
`nd_item`. The tier has two shapes of its own. `Range64` hands its kernel an `Index64`, and `fill`
uses it; `PlaceShape` hands it the bare place in a work-group, and the reductions use it.

A shape without a work-item returns `Status::Ok` and gives no command, so no backend sees an empty
grid. For a range without work-groups the runtime picks the group size and rounds the grid up, and
the entry point skips the indices past the end, so the body runs exactly once for each index and
needs no bounds check. A range that fills its groups launches a second entry point, which skips
nothing and compares nothing (BACKENDS). The last dimension varies fastest, as in C arrays and SYCL.

On CUDA the last dimension maps to `x`. The slower dimensions map to `y` and `z` while the grid
stays within CUDA's 65535 groups in each. The backend launches a larger grid with all its groups in
`x` (`backend/launch_groups`), and the entry point recovers the indices with divisions by the group
counts the shape carries. It needs no flag for that: an index past the end of the last dimension exists in such a launch alone, so every
other launch pays one comparison for each work-item, and a grid of one dimension pays none. CUDA
caps `gridDim.x` at `2^31 - 1`. A launch with more groups returns `Status::Unsupported`; for a plain
range that begins at 549 billion work-items.

A group size fixed at compile time, which a program states with the kernel property
`work_group_size<N...>` (EXTENSIONS), reaches the backend as the kernel's required size, `.reqntid`
in PTX and `LocalSize` in SPIR-V ([performance-tuning
directives](https://docs.nvidia.com/cuda/parallel-thread-execution/#performance-tuning-directives)),
which lets `ptxas` assume the block size. COMPILATION's page CODE_GENERATION says how the size gets
there.

## The kernel object

The launch passes one parameter by value, a `LaunchArgument<Shape, Kernel>` holding the shape and
kernel object (RUNTIME). Both passes verify that the object's destructor does nothing. They cannot
ask for more: MSVC writes out the copy constructor of `std::tuple`, which SYCL lets a kernel
capture, and clang 23 does not list a lambda's captures (Open question 1). The parameter-size check
(`sizeof(LaunchArgument) <= CurrentTarget::K_MAX_KERNEL_PARAM_BYTES`) runs inside the
`sycl_kernel_entry_point` body during the device pass, where `CurrentTarget` is the real GPU
target, naming the limit broken.

For an unnamed kernel, `LaunchArgument<Shape, Kernel>` is the entry point's kernel name
(`__builtin_sycl_unique_stable_name`). For a named one (`parallel_for<class Step>`), `Step` itself
is passed to `sycl_kernel_entry_point(Step)`, so its stable name matches
`sycl::get_kernel_id<Step>()` (COMPILATION). The entry point for full ranges is named
`FullRange<Step>`. No program asks for that name: bundles and kernel queries know `Step` alone.

A kernel captures by value. A lambda that captures by reference passes every check the library can
make without reflection and runs on the host target, then reads host stack addresses on the GPU and
faults there. Open question 1 names this as the first check reflection takes over.

## Options

Options follow the kernel. `DynamicLocal<float>{count}` gives each group `count` floats of local
memory sized at launch, which is what a `local_accessor` asks for. `KernelScratch` borrows memory of
the queue for the kernel, which a reduction combines its groups in. `Cooperative{}` asks for a
launch whose groups are all resident at once, as `use_root_sync` does.

An option writes a field of the request, such as the local memory size or that all groups run at
once, and the queue goes to `CooperativeLaunchCapability` (EXTENSIONS) for the latter. A new option
adds its type; a new kind of launch also adds a capability, which the plugins able to run it
implement. `Command`, `Stream` and the options already written stay as they are.

## Inside a group

`barrier(WorkGroup())` synchronises the work-items of the group. `local_memory<T>(WorkGroup())`
returns a reference to an object in the group's local memory. Every call has an object of its own,
inside a helper as well, through `static_local<Size, Align>()` (DEVICE_LIBRARY).

`SubGroup` names the calling work-item's sub-group. Where the target fixes its size (32 on NVPTX,
RDNA and the host) or a kernel requests `sub_group_size<N>`, the size is a compile-time constant and
the reductions unroll; where the driver chooses, as on Intel SPIR-V, the target is asked. The group
algorithms are free functions over `WorkGroup` or `SubGroup`, written once over `CurrentTarget`, and
SYCL's group algorithms forward to them.

## Fills

`fill(commands, destination, value, count)` writes 1-, 2- and 4-byte values with the stream's set
operation and every larger type with `FillKernel<T>`, a kernel template that the consumer's own
passes compile for each of its targets. The runtime therefore holds no device code, and a target
without a PTX fallback, such as AMD's, gets native code for the fill as for any other kernel
(RUNTIME).

## What a launch costs

| Step | `launch` on a runtime queue | SYCL `parallel_for` |
| --- | --- | --- |
| Queue lock | None: one caller at a time | The SYCL queue's mutex |
| Command record | On the stack | On the stack, through the handler |
| Held-flag check | One acquire load | One acquire load |
| Current CUDA context | One `cuCtxGetCurrent` TLS check (immune to external raw CUDA context changes) | The same |
| Calls into the plugin | Two virtual calls | Two virtual calls |
| Kernel handle | One atomic load of the inline 16-device slot; first launch resolves under the registry's lock (RUNTIME) | The same |
| Event | None | A value, and one atomic increment of the queue's count |

Both end in the same `cuLaunchKernel`. The spike of FIRST_RELEASE measured a model of these steps,
and the launch benchmark measures the steps themselves.

## The launch benchmark

`sy bench launch`
([`applications/benchmarks/launch/`](../../../applications/benchmarks/launch/README.md)) launches
one group of an empty kernel in six ways on the default device: a bare loop over `cuLaunchKernel`,
`launch` on a runtime queue, and four ways of a SYCL program, one of them with an accessor. The ways
take turns, 100 samples of 200 launches each, and it prints the median and the quartiles of the time
until the launches return and until their kernels have ended.

The bare loop has a stream, a module and a kernel of its own, written in PTX, whose argument is as
large as the one the other ways pass. So it shares nothing with the runtime but the context of the
device, and the difference between the first two lines is the share of the runtime. FIRST_RELEASE,
criterion 6, bounds it at 5%, on the time until the launches return. The benchmark is an
application, since it measures modules of five tiers, and it leaves the bare loop out, and says so,
on a device that is not CUDA's.

## Set aside

- **Commands as members of the queue.** Every new command would edit each type that takes commands.
  Free functions over the contract take a new command as a new function. CCCL's
  `cuda::launch(stream, config, kernel, args...)` has the same form.
- **Kernel parameter lists**, the form of CUDA kernels and of SYCL's free function kernels. A
  lambda's captures already carry the arguments, and a functor already names a kernel that is
  reused; a parameter list would be a second way to say the same thing.
