# tests/device/target_nvptx

The device passes of `nvidia_gpu_sm_86` and `nvidia_gpu_sm_86-generic` check each file while the
tests are built, in C++17 and in C++26. They write no code.

- `compile_nvptx_target.cpp`: the target keeps the contract, and everything it offers compiles.
- `compile_nvptx_math.cpp`: every math function, for `float` and `double`.
- `compile_nvptx_matrix.cpp`: the products of matrix fragments in every order.
- `compile_nvptx_sizes.cpp`: the comment with a block size.
- `compile_nvptx_generic_name.cpp`: which part of a target's name is the architecture.
- `compile_nvptx_kernel_object.cpp`: how large a kernel object may be.
- `compile_current_target.cpp`: the header names the target of the pass.
