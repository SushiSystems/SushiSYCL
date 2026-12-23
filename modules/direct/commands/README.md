# commands

The contracts of the direct tier: what a launch hands to the library, and what a type has to offer to
take commands or to shape a launch.

| Header | Holds |
| --- | --- |
| `launch_request.hpp` | `LaunchRequest`, one launch: its kernel slot, its argument and its sizes |
| `work_size.hpp` | `WorkSize`, the work-items in each of three dimensions, the slowest first |
| `is_commands.hpp` | `is_commands_v<T>`, which holds for an object that takes commands |
| `is_launch_shape.hpp` | `is_launch_shape_v<T, Kernel>`, which holds for the index space of a launch |
| `declared_value.hpp` | `declared_value<T>()`, a value for compile-time checks |

Everything that runs a kernel goes through these two contracts. A new receiver of commands is a type
with `launch(LaunchRequest)` and `set(destination, element, count)`; a new index space is a type with
`global_size()`, `local_size()` and `run_item(kernel, slice, row, column)`. Neither needs a change in
`modules/direct/launch/`.

The contracts are C++17 traits, so a header states them with a `static_assert` in every language
mode. A kernel's device pass reads these headers, so they include only the four standard headers of
the header budget (`docs/design/COMPILATION/COMPILE_SPEED.md`); `declared_value` is there because
`std::declval` would bring `<utility>`.

The module depends on `kernel_slots` and `status`.
