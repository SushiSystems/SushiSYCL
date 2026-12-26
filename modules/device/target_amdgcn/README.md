# target_amdgcn

What the device pass for an AMD GPU compiles a kernel against.

- `SushiSYCL/target_amdgcn/amdgcn_target.hpp`: `AmdgcnTarget`, the GPU's side of `target_contract`.
- `SushiSYCL/target_amdgcn/amdgcn_math.hpp`: `AmdgcnMath`. Functions the GPU has an instruction for
  are clang's built-ins. The others come from `ocml`, AMD's device library, which the driver links
  into the code object.
- `SushiSYCL/target_amdgcn/amdgcn_architecture.hpp`: `amdgcn_architecture()`, the number of a name
  such as `gfx1036`, or 0 for a text of another form. A generic name such as `gfx10_3_generic` has the
  number of the oldest GPU of its family.
- `SushiSYCL/target_amdgcn/amdgcn_generic_architectures.hpp`: the generic architectures and the GPUs
  their code objects run on. The compiler and the `hip` plugin read it; no kernel does.
- `SushiSYCL/target_amdgcn/amdgcn_kernel_object.hpp`: the largest kernel object. The `hip` plugin
  tells a program the same number.
- `SushiSYCL/target_amdgcn/current_target.hpp`: makes `AmdgcnTarget` the `CurrentTarget` of a pass.
  The driver names this header.

A sub-group is a wave of 32 lanes, whose work-items follow each other in the work-group. The target
serves GPUs with waves of 32: RDNA, `gfx10` and later.

The barrier instructions of the GPU order no memory, so a fence stands on each side of every
barrier.

The kernel object has at most 4,096 bytes, the limit of HIP.

The module depends on `gpu_builtins`, `shuffle_groups` and `target_contract`.

The checks are in `tests/device/target_amdgcn/`. `docs/design/DEVICE_LIBRARY/README.md` holds the
design.
