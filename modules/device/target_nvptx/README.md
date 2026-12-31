# target_nvptx

What the device pass for an NVIDIA GPU compiles a kernel against.

- `SushiSYCL/target_nvptx/nvptx_target.hpp`: `NvptxTarget`, the GPU's side of `target_contract`.
- `SushiSYCL/target_nvptx/nvptx_math.hpp`: `NvptxMath`. Functions the GPU has an instruction for are
  clang's built-ins; `sqrt` and `fma` take the `__builtin_elementwise_` form, which never becomes a
  call of the library. The others come from NVIDIA's libdevice, which the driver links into the pass.
- `SushiSYCL/target_nvptx/nvptx_matrix.hpp`: `NvptxMatrix`, products of 16 by 16 fragments of 16-bit
  numbers through clang's `__hmma_m16n16k16` built-ins, which every GPU from SM 7.0 on has.
- `SushiSYCL/target_nvptx/nvptx_sizes.hpp`: `NvptxSizes`, which leaves the block size a kernel fixes
  as a comment in the PTX. `sushisycl++` turns it into `.reqntid`.
- `SushiSYCL/target_nvptx/nvptx_generic_name.hpp`: splits the name of a target such as
  `nvidia_gpu_sm_75-generic`. The compiler and the `cuda` plugin read it, and no kernel does.
- `SushiSYCL/target_nvptx/nvptx_kernel_object.hpp`: the largest kernel object. The `cuda` plugin
  tells a program the same number.
- `SushiSYCL/target_nvptx/current_target.hpp`: makes `NvptxTarget` the `CurrentTarget` of a pass.
  The driver names this header.

A work-group is a CUDA block. A sub-group is a warp: 32 work-items whose numbers in the work-group
follow each other. A CUDA dimension `x` is the last SYCL dimension, the fastest one.

`any` over a work-group is one barrier that combines the values, `bar.red.or`, and takes no local
memory.

A barrier of CUDA orders the memory of the block. A barrier that a wider scope must see has a fence
on each side.

The kernel object has at most 4,352 bytes, the limit of PTX 8.0.

The module depends on `gpu_builtins`, `shuffle_groups` and `target_contract`.

The checks are in `tests/device/target_nvptx/`. `docs/design/DEVICE_LIBRARY/README.md` holds the
design.
