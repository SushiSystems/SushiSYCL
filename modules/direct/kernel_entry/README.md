# kernel_entry

The one place where the front end's contract meets the runtime: the function clang turns into a
kernel, and the slot that names the kernel to the library.

| Header | Holds |
| --- | --- |
| `kernel_entry.hpp` | `KernelEntry`, with the entry point and the `sycl_kernel_launch` the front end calls in its place |
| `kernel_slot_of.hpp` | `kernel_slot_of<Name, Argument>`, the slot of a kernel in the source that launches it |
| `kernel_name.hpp` | `KernelName<Name, Argument>`, the type that names a kernel to the front end |
| `source_anchor.hpp` | `K_SOURCE_ANCHOR`, whose address names a source and its device image |
| `device_invoker.hpp` | `run_on_device()`, the body of every kernel in a device pass |
| `group_item.hpp` | `run_group_item()`, which finds the group of a work-item when the device counts all groups in one dimension |
| `range_item.hpp` | `run_range_item()`, which turns the number of a work-item into the indices of a range, and `RangeEnd`, which says whether it may be past the end |
| `launch_argument.hpp` | `LaunchArgument`, the one parameter of every kernel: a shape and the kernel object |
| `front_end.hpp` | `SUSHISYCL_COMPILES_KERNELS`, 1 in a source `sushisycl++` compiles with `-fsycl` |

clang replaces the body of a function marked `[[clang::sycl_kernel_entry_point(Name)]]` with a call
of `sycl_kernel_launch<Name>(symbol, argument)`. `KernelEntry` fills the launch request there and
passes it to the receiver through a plain function pointer: the front end allows one entry point per
kernel name, and a kernel may be launched through several receivers.

The slot has hidden visibility, so two binaries that contain the same kernel keep a slot each. It
names its source by the address of `K_SOURCE_ANCHOR`, which every source has of its own. Two sources
of one program may hold kernels of one symbol, for example unnamed lambdas in functions of one name
in unnamed namespaces, and each launch then finds the image its own source was compiled to. Sources
that launch the same kernel share a slot, and either image serves it.

In a device pass the entry point is the kernel. `run_on_device()` asks the `CurrentTarget` which
work-item it is and runs that one. A launch with work-groups hands the kernel its `WorkItemPlace`. A
backend may put all groups of a launch in the last dimension (`modules/backend/launch_groups/`). A
group index past the end of that dimension tells the work-item so, and it divides the index by the
shape's `group_counts()`. The comparison is all the other launches pay.

A plain range of more than `K_RANGE_GROUP_SIZE` work-items runs as full groups of that size in one
dimension, and a smaller one as one group of its own size. The last group is full too, so the
work-items past the end of the range leave at once, and the others get the indices their number
stands for from the shape's `indices_of()`. `KernelEntry::enter_full_range()` is a second entry
point, named `FullRange<Name>`, for a range that fills its groups. Such a range has no work-item past
the end, so none checks for it. Every function on the way to the kernel's body is inlined, and the
body is called at one place. A kernel object the device cannot take stops the compiler with one line. The
sizes a kernel fixes through `KernelNeeds` go to the target's `fix_group_size` and
`fix_sub_group_size` first.

A source compiled by any other compiler sees `LaunchArgument` alone.

The module depends on `commands`, `current_target`, `kernel_slots`, `status`, `target_contract` and
`target_host`.

`docs/design/COMPILATION/README.md` holds the contract with the front end. The tests are in
`tests/direct/kernel_entry/`.
