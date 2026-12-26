# target_spirv

What the device pass for SPIR-V compiles a kernel against. Intel GPUs take it through Level Zero.

- `SushiSYCL/target_spirv/spirv_target.hpp`: `SpirvTarget`, the GPU's side of `target_contract`.
- `SushiSYCL/target_spirv/spirv_math.hpp`: `SpirvMath`, the instructions of OpenCL.std. The GPU's
  driver supplies their code, so the pass links no library.
- `SushiSYCL/target_spirv/spirv_instructions.hpp`: the functions whose calls `llvm-spirv` turns into
  atomic instructions, barriers and the shuffle of a sub-group. Each is an instruction of SPIR-V
  1.4 itself except the addition of floating-point atomics.
- `SushiSYCL/target_spirv/spirv_operations.hpp`: `SpirvOperations`, the atomic operations, and
  `spirv_words.hpp`, SPIR-V's numbers for scopes and memory orders.
- `SushiSYCL/target_spirv/spirv_variables.hpp`: the variables that tell a work-item its place.
- `SushiSYCL/target_spirv/spirv_sizes.hpp`: `SpirvSizes`, which calls an empty function named for
  each size a kernel fixes. `sushisycl++` turns the calls into the execution modes `LocalSize` and
  `SubgroupSize`.
- `SushiSYCL/target_spirv/spirv_kernel_object.hpp`: the largest kernel object. The `level_zero` plugin
  tells a program the same number.
- `SushiSYCL/target_spirv/current_target.hpp`: makes `SpirvTarget` the `CurrentTarget` of a pass.
  The driver names this header.

The GPU's driver chooses the size of a sub-group when it compiles a kernel that fixes none, 8, 16 or
32, so
`sub_group_max_size()` is known at run time alone. A work-group has at most 128 sub-groups.

The kernel object has at most 2,048 bytes, the limit of Intel's GPUs.

The module depends on `gpu_builtins`, `shuffle_groups` and `target_contract`.

The checks are in `tests/device/target_spirv/`. `docs/design/DEVICE_LIBRARY/README.md` holds the
design.
