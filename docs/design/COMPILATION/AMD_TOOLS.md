# AMD tools

An AMD GPU runs a code object: an ELF file built for one architecture, such as `gfx1030`. Compiling
one needs a front end with LLVM's AMDGPU code generator, LLVM's `ld.lld` to link it, and AMD's
device libraries, the bitcode that holds the math. Running one needs the HIP runtime. This page
reviews how other implementations obtain these, and records what SushiSYCL takes for the
`amd_gpu_gfx<NNNN>` target (COMPILATION, Solution). The `hip` plugin is in
BACKENDS and the AMD primitives in DEVICE_LIBRARY.

## Literature review

- **DPC++ and Codeplay's oneAPI for AMD GPUs.** Codeplay's guide runs on Linux only, starts by
  installing the GPU driver and the ROCm stack, and compiles with `-fsycl-targets=amdgcn-amd-amdhsa`
  and `--offload-arch=gfx1030`. Its 2024.0.0 release did not work with HIP 5.5 or later, "due to a
  change in the bitcode libraries being distributed by HIP" ([2024.0.0
  guide](https://developer.codeplay.com/products/oneapi/amd/2024.0.0/guides/get-started-guide-amd.html),
  [2025.2.0
  guide](https://developer.codeplay.com/products/oneapi/amd/2025.2.0/guides/get-started-guide-amd)).
- **AdaptiveCpp.** Its generic flow generates AMD code in the running program and links ROCm's
  `ocml.bc` there (`LLVMToAmdgpu.cpp`), so the user's machine holds LLVM and the device libraries
  ([compilation flows](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/doc/compilation.md)).
- **Blender Cycles** compiles its HIP kernels ahead of time with AMD's HIP SDK, which is needed to
  compile and not to run ([GPU
  binaries](https://developer.blender.org/docs/handbook/building_blender/cycles_gpu_binaries/)). At
  run time it loads HIP through `hipew`, its own declarations of the HIP interface: it tries
  `amdhip64_7.dll` and `amdhip64_6.dll` on Windows, `libamdhip64.so`, `.so.7` and `.so.6` on Linux
  with `/opt/rocm` paths among them, and reports an old driver when none loads
  (`extern/hipew/src/hipew.c`, [repository](https://github.com/blender/blender)). Blender 4.5 asks
  for Radeon Software 24.6.1 on Windows and Radeon Software 23.40 or ROCm 6.0 on Linux
  ([manual](https://docs.blender.org/manual/en/4.5/render/cycles/gpu_rendering.html)).
- **ROCm's device libraries** (`ocml`, `ockl` and the `oclc_*` files that fix the ISA version, the
  code object ABI and the math modes) are open source under the University of Illinois/NCSA licence,
  in `amd/device-libs` of [ROCm's llvm-project](https://github.com/ROCm/llvm-project). In the
  ROCm 10.1.0 tree that sushicore provisions on the owner's machine they take 3.5 MB, beside 8.3 GB
  of the rest of ROCm.
- **Bitcode and its reader.** The ROCm 10.1.0 bitcode was written by AMD's clang 24.0.0git. A probe
  on the owner's machine: the `llvm-link` of the intel/llvm clang 21 release refuses `ocml.bc` with
  "Unknown attribute kind (106) (Producer: 'LLVM24.0.0git' Reader: 'LLVM 21.0.0git')", and the one
  of the clang 23 nightly reads it. An LLVM older than the one that wrote the bitcode can refuse
  it; Codeplay's HIP 5.5 note names a change in the same libraries.
- **The front ends on the owner's machine.** The intel/llvm clang 21 release lists the `amdgcn`,
  `nvptx64` and `spirv64` code generators. The clang 23 nightly that COMPILATION runs lists
  `nvptx64` and `spirv64` only.
- **Generic targets.** LLVM's AMDGPU back end offers `gfx10-3-generic`, `gfx11-generic`,
  `gfx12-generic` and others: one code object for a family, at "some cost in performance", and
  only with code object version 6 ([AMDGPU usage](https://llvm.org/docs/AMDGPUUsage.html)).
  ROCm 10.1.0's device libraries carry `oclc_isa_version` files for them.
- **`amdgcnspirv`.** ROCm compiles HIP to SPIR-V for AMD GPUs and finishes the compile on the
  user's machine, with "extra run time overhead"; ROCm 6.4 introduced it as beta
  ([ROCm SPIR-V](https://rocm.docs.amd.com/projects/llvm-project/en/latest/conceptual/spirv.html)).
- **The runtime on the user's machine.** On the owner's Windows machine, AMD's display driver
  31.0.22044.1 installed `amdhip64.dll` (HIP 5.7.31541, 19.4 MB) and `amd_comgr.dll` (105.4 MB) in
  System32, and `hipGetDeviceCount` through that library reports one device, "AMD Radeon(TM)
  Graphics", the Ryzen 7600X's integrated GPU.

## The choice

DPC++ and Blender compile AMD kernels ahead of time, one code object per architecture, with clang
and `ld.lld`. SushiSYCL takes that pipeline, as it took DPC++'s for NVIDIA (page NVIDIA_TOOLS).
AdaptiveCpp's generic flow and ROCm's `amdgcnspirv` finish the compile on the user's machine;
COMPILATION's review sets that route aside, and its reasons hold for AMD as they do for NVIDIA. An
AMD GPU has no PTX to fall back on, so a code object must exist for each architecture a program runs
on, or for the family it is in (page PORTABLE_CODE).

DPC++ uses the device libraries that the installed ROCm distributes, and Codeplay's users lost
HIP 5.5 and later when those changed.

**Ruling: the front end writes LLVM code and AMD's own LLVM finishes it.** The clang 23 nightly that
parses SYCL lists no AMDGPU code generator, but its AST and its LLVM code know the target: the pass
with the triple `amdgcn-amd-amdhsa` and `-emit-llvm-bc` needs none. It runs at `-O1`, which inlines
the kernel into its entry point and gives work-group memory its address space. The clang of a ROCm
then reads that code with `-x ir`, optimises it at `-O3` for the GPU, links the device libraries
with `-mlink-builtin-bitcode` and writes an object, and the `ld.lld` beside it writes the code
object. It ignores the host libraries that Microsoft's headers name for the linker. Every step that
knows the GPU is AMD's, one front end parses the source for every target, and the bitcode of the
device libraries meets the LLVM that wrote it. Decided on 2026-12-24 under the owner's delegation;
it takes the place of an own build of LLVM with the AMDGPU target.

**Ruling: the AMD tools are the `lib/llvm` folder of a ROCm, named by `amd_tools`.** The target
reads `clang` and `ld.lld` from its `bin/` and four files from `amdgcn/bitcode/`: `ocml.bc`,
`oclc_unsafe_math_off.bc`, `oclc_finite_only_off.bc` and the `oclc_isa_version_<NNNN>.bc` of the
architecture. LLVM reads code of its own version and of older ones, so the ROCm's LLVM is as new as
the front end's or newer; ROCm 10.1.0 holds a 24. sushicore already provisions that ROCm on Windows.

**Ruling: the code object has version 5, and 6 for a generic architecture.** HIP 6 and later load
version 5, which is the `hip` plugin's floor (BACKENDS). Generic architectures exist from version 6
on alone.

**Ruling: the AMD target covers RDNA GPUs in wave32 in phase 6.** RDNA GPUs (`gfx10*`, `gfx11*`,
`gfx12*`) run with `-target-feature +wavefrontsize32` (32-lane sub-groups), matching the owner's
integrated Radeon that phase 6 tests on. CDNA and GCN GPUs (`gfx9*`, wave64 only) are refused in
phase 6 because no hardware is available to verify them. `sub_group_max_size()` is a function of the
target (DEVICE_LIBRARY), so waves of 64 add a target later without reshaping kernel-side code.

**Ruling: the user's machine needs AMD's display driver on Windows and the HIP runtime on Linux.**
The `hip` plugin loads HIP 6 or later (BACKENDS). AMD's Windows driver installs that library, and
on Linux ROCm or AMD's Linux driver packages do. The owner's driver ships HIP 5.7 under the older
name `amdhip64.dll`, so the AMD phases run on that machine after a driver update.

The target's name is `amd_gpu_gfx<NNNN>`, DPC++'s spelling, so a consumer's target list carries
over. The image holds one code object per listed architecture under the payload kind `HSAC`.
COMPILATION phase 6 builds the target.
