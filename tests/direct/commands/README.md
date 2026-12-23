# tests/direct/commands

Every check of this folder runs in the compiler.

- `compile_is_commands.cpp`, `compile_is_launch_shape.cpp`: what counts as a receiver of commands and
  as an index space.
- `compile_launch_request.cpp`, `compile_work_size.cpp`: the structs a launch hands to the library.
- `compile_declared_value.cpp`: the type of a declared value.

`tests/direct/looped_commands.hpp` holds `LoopedCommands`, the receiver the folders beside this one
share. It runs a launch in a loop and a set byte by byte, so they need no runtime library.
