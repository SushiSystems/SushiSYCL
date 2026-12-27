# tests/device/gpu_builtins

The device pass of an NVIDIA and of an AMD GPU checks each file while the tests are built, in C++17
and in C++26. It writes no code.

- `compile_native_half.cpp`: the numbers `_Float16` turns into and back.
- `compile_scoped_operations.cpp`: clang's numbers for orders and scopes.
- `compile_spaced_atomics.cpp`: the atomic operations of every type in every memory.
- `compile_front_end_memory.cpp`: both kinds of local memory.
- `compile_memory_comparison.cpp`: `memcmp` under both of its names.
- `compile_unused_sizes.cpp`: sizes a kernel fixes compile to nothing.
- `compile_trap_refusal.cpp`: the end of a kernel that asks for too much.
