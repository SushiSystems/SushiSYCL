# amdgcn_target

An internal module: `applications/sushisycl_cxx` puts it in the target table of `sushisycl++` and no
consumer includes its headers.

- `SushiSYCL/amdgcn_target/amdgcn_target.hpp`: `AmdgcnTarget`, the targets `amd_gpu_gfx<NNNN>` from
  `gfx1010` on. Older GPUs have waves of 64 work-items alone. Four more names stand for a family
  each: `amd_gpu_gfx10-1-generic`, `amd_gpu_gfx10-3-generic`, `amd_gpu_gfx11-generic` and
  `amd_gpu_gfx12-generic`.
- `SushiSYCL/amdgcn_target/amdgcn_compiler.hpp`: `AmdgcnCompiler`, their device pass.

`any-machine` holds the four generic names, and `this-machine` the architecture of each AMD GPU.

The front end writes LLVM code. AMD's own clang reads that, links AMD's device libraries and writes an
object, and `ld.lld` turns the object into a code object, which the image takes as `HSAC`. Its version
is 5, which HIP 6 and later load, and 6 for a generic architecture, which has none older. Kernel names are read from the descriptors in the code object's
symbols.

The tools come from the folder `amd_tools` names, a ROCm's `lib/llvm`: `clang` and
`ld.lld` in its `bin/`, the libraries in `amdgcn/bitcode/`. Their LLVM is as new as the front end's or newer, since an older one cannot read the
front end's code.

The module depends on `driver` for the interfaces `DeviceTarget` and `DeviceCompiler`, and its
sources on `target_amdgcn` and `target_contract` for the names and numbers of the architectures.

The tests are in `tests/compiler/amdgcn_target/`. `docs/design/COMPILATION/AMD_TOOLS.md` holds the
design.
