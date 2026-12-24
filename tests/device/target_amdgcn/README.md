# tests/device/target_amdgcn

The device pass of `amd_gpu_gfx1036` checks each file while the tests are built, in C++17 and in
C++26. It writes no code.

- `compile_amdgcn_target.cpp`: the target keeps the contract, and everything it offers compiles.
- `compile_amdgcn_math.cpp`: every math function, for `float` and `double`.
- `compile_amdgcn_architecture.cpp`: names of architectures become numbers, and other texts 0.
- `compile_current_target.cpp`: the header names the target of the pass.
