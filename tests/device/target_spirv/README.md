# tests/device/target_spirv

The device pass of `spir64` checks each file while the tests are built, in C++17 and in C++26. It
writes no code.

- `compile_spirv_target.cpp`: the target keeps the contract, and everything it offers compiles.
- `compile_spirv_math.cpp`: every math function, for `float` and `double`.
- `compile_spirv_instructions.cpp`: the functions named for atomic instructions, barriers and the
  shuffle.
- `compile_spirv_operations.cpp`: the atomic operations of every type in every memory.
- `compile_spirv_sizes.cpp`: the calls that name the sizes of a kernel.
- `compile_spirv_variables.cpp`: each variable of a work-item.
- `compile_spirv_words.cpp`: SPIR-V's numbers for scopes and orders, against its specification.
- `compile_spirv_kernel_object.cpp`: how large a kernel object may be.
- `compile_current_target.cpp`: the header names the target of the pass.
