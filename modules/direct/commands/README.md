# commands

The contracts of the direct tier: what a launch hands to the library, and what a type has to offer
to take commands or to shape a launch.

| Header | Holds |
| --- | --- |
| `launch_request.hpp` | `LaunchRequest`, one launch: its kernel slot, its argument and its sizes |
| `scratch_request.hpp` | `ScratchRequest`, the memory a kernel borrows from its queue, and `ScratchMemory`, where it is |
| `range_division.hpp` | `RangeDivision`, how a device wants a range to be cut into work-groups |
| `user_kernel.hpp` | `UserKernel<Kernel>`, the type a program gave when a kernel wraps another |
| `call_kernel.hpp` | `call_kernel(kernel, items...)`, the one call of a kernel's function object, whose body stands in place of the call |
| `kernel_needs.hpp` | `KernelNeeds<Kernel>`, what every launch of a kernel must offer |
| `group_needs.hpp` | `GroupNeeds`, the sizes of work-groups a kernel takes |
| `device_needs.hpp` | `DeviceNeeds`, what a device must have to run a kernel |
| `work_size.hpp` | `WorkSize`, the work-items in each of three dimensions, the slowest first |
| `is_commands.hpp` | `is_commands_v<T>`, which holds for an object that takes commands |
| `is_launch_shape.hpp` | `is_launch_shape_v<T, Kernel>`, which holds for the index space of a launch |
| `is_launch_option.hpp` | `is_launch_option_v<T>`, which holds for what may follow the kernel of a launch |
| `declared_value.hpp` | `declared_value<T>()`, a value for compile-time checks |

Everything that runs a kernel goes through these contracts, and a new type of any kind needs no
change in `modules/direct/launch/`:

- A receiver of commands has `launch(LaunchRequest)` and `set(destination, element, count)`.
- An index space has `global_size()`, `local_size()` and one form of `run_item`:
  `run_item(kernel, slice, row, column)` without work-groups, or `run_item(kernel, place)` with a
  `WorkItemPlace` for work-groups. The form decides how the kernel is compiled for the host.
- An option has `apply_to(LaunchRequest&)`.

A kernel that borrows memory learns where it is before its object is copied: the receiver of the
launch calls `ScratchRequest::place` with the object. The counters are 0 when the kernel begins, and
it leaves them at 0; the bytes hold anything.

A kernel type says through a specialisation of `KernelNeeds` which work-groups and which devices it
takes. `launch` refuses other groups with `Status::InvalidGroupSize`, and the request carries the
device's part to the receiver, which refuses with `Status::Unsupported`, or with
`Status::WeakerProgress` when the device promises less progress than `ProgressNeeds` asks for. A
kernel whose groups wait for each other sets `GroupNeeds::runs_together`, and the receiver runs all
of them at once. A size the kernel fixes is
a constant in its code, and the device pass hands it to the target. A kernel without a
specialisation asks for nothing and pays nothing.

The contracts are C++17 traits, so a header states them with a `static_assert` in every language
mode. A kernel's device pass reads these headers, so they include only the four standard headers of
the header budget (`docs/design/COMPILATION/COMPILE_SPEED.md`); `declared_value` is there because
`std::declval` would bring `<utility>`.

`may_copy_bytes_v<Value>` says whether a command takes a value to copy its bytes: its destructor
does nothing. The copy constructor is not asked, because MSVC writes out that of `std::tuple`.

The module depends on `kernel_slots`, `status` and `target_contract`.
