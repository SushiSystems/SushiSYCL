# tests/direct/commands

The `compile_*.cpp` run in the compiler.

- `compile_is_commands.cpp`, `compile_is_launch_shape.cpp`: what counts as a receiver of commands
  and as an index space.
- `compile_launch_request.cpp`, `compile_work_size.cpp`: the structs a launch hands to the library.
- `compile_scratch_request.cpp`, `compile_range_division.cpp`: the memory a kernel borrows, and how
  many groups serve a range.
- `test_narrow_divisor.cpp`: divisors beside every power of 2 divide the numbers at the ends of
  their multiples, and the last number of 32 bits, as `/` does.
- `test_numbered_range.cpp`: the number of a work-item stands for the indices a nested loop gives it,
  with fewer dimensions and on both sides of 2^32 work-items too.
- `compile_item_indices.cpp`: the indices of missing dimensions are 0.
- `compile_group_needs.cpp`, `compile_device_needs.cpp`, `compile_kernel_needs.cpp`: which groups
  and devices a kernel takes, and that most kernels take any.
- `compile_user_kernel.cpp`: a wrapped kernel is known by the type inside.
- `compile_call_kernel.cpp`: a kernel gets its work-item itself, or none.
- `compile_declared_value.cpp`: the type of a declared value.
- `compile_may_copy_bytes.cpp`: a value that owns something is refused, a `std::tuple` of numbers is
  not.

`tests/direct/looped_commands.hpp` holds `LoopedCommands`, the receiver the folders beside this one
share. It runs a launch in a loop, lends it memory and sets byte by byte, so they need no runtime
library.
