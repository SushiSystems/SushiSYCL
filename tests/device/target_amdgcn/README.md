# tests/device/target_amdgcn

The device passes of `amd_gpu_gfx1036` and `amd_gpu_gfx10-3-generic` check each file while the tests
are built, in C++17 and in C++26. They write no code.

- `compile_amdgcn_target.cpp`: the target keeps the contract, everything it offers compiles, and its
  architecture is that of the pass, for a generic one the oldest GPU of the family.
- `compile_amdgcn_math.cpp`: every math function, for `float` and `double`.
- `compile_amdgcn_architecture.cpp`: names of architectures become numbers, and other texts 0.
- `compile_amdgcn_generic_architectures.cpp`: which GPUs a generic architecture serves.
- `compile_amdgcn_kernel_object.cpp`: how large a kernel object may be.
- `compile_current_target.cpp`: the header names the target of the pass.
