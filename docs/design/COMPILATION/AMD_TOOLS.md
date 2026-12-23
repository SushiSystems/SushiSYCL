# AMD tools

An AMD GPU runs a code object: an ELF file built for one architecture, such as `gfx1030`. Compiling
one needs a front end with LLVM's AMDGPU code generator, LLVM's `ld.lld` to link it, and AMD's
device libraries, the bitcode that holds the math. Running one needs the HIP runtime. This page
reviews how other implementations obtain these, and records what SushiSYCL takes for the
`amd_gpu_gfx<NNNN>` target that follows v0.1.0 (COMPILATION, Solution). The `hip` plugin is in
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
on; generic targets are Open question 7.

DPC++ uses the device libraries that the installed ROCm distributes, and Codeplay's users lost
HIP 5.5 and later when those changed.

**Ruling: the AMD target compiles with LLVM alone.** The device pass targets
`amdgcn-amd-amdhsa` with the architecture as its CPU and links the device libraries with
`-mlink-builtin-bitcode`; the front end's `ld.lld` links the object into a code object. No AMD tool
runs. Because the v0.1.0 clang 23 nightly omits the AMDGPU code generator, phase 6 configures
`FrontEnd` to use either an upstream clang release once local memory lands (preferred, keeping one
front end across all targets) or a pinned intel/llvm build compiled with `AMDGPU;NVPTX;SPIRV;X86`
targets (COMPILATION, Open question 6).

**Ruling: the device libraries are built at setup by the front end that links them.** When a
target is an AMD GPU, `sy setup` fetches `amd/device-libs` at a pinned ROCm tag and builds it with
the configured front end, so the bitcode's writer and its reader are one LLVM. The pin sits beside
the NVIDIA one in sushicore's toolchain table. A front-end upgrade rebuilds them.

**Ruling: the AMD target covers RDNA GPUs in wave32 in phase 6.** RDNA GPUs (`gfx10*`, `gfx11*`,
`gfx12*`) run with `-target-feature +wavefrontsize32` (32-lane sub-groups), matching the owner's
integrated Radeon that phase 6 tests on. CDNA and GCN GPUs (`gfx9*`, wave64 only) are refused in
phase 6 because no hardware is available to verify them; `TargetIntrinsics` exposes
`K_DEFAULT_SUB_GROUP_SIZE` as a target property (DEVICE_LIBRARY) so wave64 support adds a target
configuration later without reshaping kernel-side code.

**Ruling: the user's machine needs AMD's display driver on Windows and the HIP runtime on Linux.**
The `hip` plugin loads HIP 6 or later (BACKENDS). AMD's Windows driver installs that library, and
on Linux ROCm or AMD's Linux driver packages do. The owner's driver ships HIP 5.7 under the older
name `amdhip64.dll`, so the AMD phases run on that machine after a driver update.

The target's name is `amd_gpu_gfx<NNNN>`, DPC++'s spelling, so a consumer's target list carries
over. The image holds one code object per listed architecture under the payload kind `HSAC`.
COMPILATION phase 6 builds the target.
