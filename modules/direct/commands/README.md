# commands

The contracts of the direct tier: what a launch hands to the library, and what a type has to offer
to take commands or to shape a launch.

| Header | Holds |
| --- | --- |
| `launch_request.hpp` | `LaunchRequest`, one launch: its kernel slot, its argument and its sizes |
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

The contracts are C++17 traits, so a header states them with a `static_assert` in every language
mode. A kernel's device pass reads these headers, so they include only the four standard headers of
the header budget (`docs/design/COMPILATION/COMPILE_SPEED.md`); `declared_value` is there because
`std::declval` would bring `<utility>`.

The module depends on `kernel_slots`, `status` and `target_contract`.
