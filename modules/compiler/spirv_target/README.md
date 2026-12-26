# spirv_target

An internal module: `applications/sushisycl_cxx` puts it in the target table of `sushisycl++` and no
consumer includes its headers.

- `SushiSYCL/spirv_target/spirv_target.hpp`: `SpirvTarget`, the target `spir64`.
- `SushiSYCL/spirv_target/spirv_compiler.hpp`: `SpirvCompiler`, its device pass.

`any-machine` holds `spir64`, and `this-machine` holds it where the Level Zero backend finds a device.

The front end writes LLVM code, and the `llvm-spirv` beside it translates that to SPIR-V 1.4, which
the image takes as `SPRV`. The GPU's driver compiles it when the program loads it. Kernel names are
read from the module's entry points.

A kernel that fixes the size of its groups or sub-groups calls an empty function named for it
(`modules/device/target_spirv/`). The device pass drops these calls from the module and gives each
kernel that reaches one the execution mode `LocalSize` or `SubgroupSize`, because the front end
writes neither.

The module depends on `driver` for the interfaces `DeviceTarget` and `DeviceCompiler`.

The tests are in `tests/compiler/spirv_target/`. `docs/design/COMPILATION/INTEL_TOOLS.md` holds the
design.
