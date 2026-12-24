# Intel tools

An Intel GPU takes SPIR-V, which its driver compiles when a module loads, or a native binary that
Intel's offline compiler `ocloc` writes ahead of time. Running either needs the Level Zero loader
and Intel's GPU driver. This page reviews how other implementations produce and load that code, and
records what SushiSYCL takes for the `spir64` target (COMPILATION, Solution). The `level_zero`
plugin is in BACKENDS and the SPIR-V primitives in DEVICE_LIBRARY.

## Literature review

- **DPC++** compiles SYCL kernels to SPIR-V by default, and the driver compiles them at load.
  Compiling for an Intel GPU ahead of time needs `ocloc`, which can write binaries for the OpenCL or
  the Level Zero backend. Intel's 2025.2 guide says `ocloc` is not packaged with the compiler and
  comes with the GPU driver, "whether or not you have an Intel GPU on your system" ([ahead-of-time
  compilation](https://www.intel.com/content/www/us/en/docs/dpcpp-cpp-compiler/developer-guide-reference/2025-2/ahead-of-time-compilation.html)).
  DPC++'s own cache of compiled binaries between runs, `SYCL_CACHE_PERSISTENT`, is off by default
  ([kernel and program cache](https://intel.github.io/llvm/design/KernelProgramCache.html)).
- **Intel's compute runtime**, the Level Zero and OpenCL driver on Linux, keeps compiled kernels on
  disk itself, with `NEO_CACHE_PERSISTENT` on by default
  ([COMPILER_CACHE.md](https://sources.debian.org/src/intel-compute-runtime/26.05.37020.3-1/programmers-guide/COMPILER_CACHE.md)).
- **AdaptiveCpp** generates SPIR-V in the running program through the Khronos LLVM-to-SPIR-V
  translator (`LLVMToSpirv.cpp`,
  [compilation flows](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/doc/compilation.md)).
- **LLVM's SPIR-V back end** became an official target in LLVM 20, "providing OpenCL and SYCL
  conformance" and "a robust alternative to the Khronos SPIR-V LLVM Translator" ([LLVM 20 release
  notes](https://sources.debian.org/src/llvm-toolchain-20/1%3A20.1.8-1/llvm/docs/ReleaseNotes.md),
  [SPIR-V target](https://www.llvm.org/docs/SPIRVUsage.html)). The clang 23 nightly on the owner's
  machine carries both: the `spirv64` code generator and `llvm-spirv.exe`.
- **SPIR-V's OpenCL.std extended instruction set** holds the math functions as instructions, so the
  driver's compiler supplies their code
  ([specification](https://registry.khronos.org/SPIR-V/specs/unified1/OpenCL.ExtendedInstructionSet.100.html)).
- **The Level Zero loader** is open source and built for Linux and Windows
  ([level-zero](https://github.com/oneapi-src/level-zero)). On Windows it loads drivers from
  System32 only. Intel's 2023 guide names the Linux packages `level-zero` and `intel-level-zero-gpu`
  ([Level Zero
  switch](https://www.intel.com/content/www/us/en/docs/dpcpp-cpp-compiler/developer-guide-reference/2023-2/intel-oneapi-level-zero-switch.html)).
- **The owner's machine** holds an NVIDIA and an AMD GPU and no Intel GPU.

## The choice

DPC++ is Intel's own SYCL implementation, and its default for Intel GPUs is SPIR-V that the driver
compiles at load. SushiSYCL takes it. On Linux the driver's own cache spares a program the compile
on every launch after the first. SushiSYCL keeps no cache of its own; whether it needs one, or
native binaries, is Open question 8.

**Ruling: the SPIR-V target compiles through the Khronos translator.** The device pass targets
`spir64-unknown-unknown` and the `llvm-spirv` beside the front end turns its bitcode into SPIR-V
1.4, as DPC++ and AdaptiveCpp do. The translator may use four extensions: the addition of
floating-point atomics, branch hints, functions shared by several modules, and the instruction set
of line tables. Every other one stays off, so that a module asks a driver for nothing it was not
written for. The headers declare the functions the translator knows, as they declare libdevice's
for NVIDIA, so the pass needs no option of Intel's clang for them. The pass does not vectorise,
since the GPU's compiler does. LLVM's SPIR-V back end is Open question 9.

**Ruling: compiling for Intel needs no file from Intel.** Math becomes OpenCL.std instructions
(DEVICE_LIBRARY), so no device library is linked, and the target fetches nothing at setup.

**Ruling: the user's machine needs the Level Zero loader and Intel's GPU driver.** The
`level_zero` plugin loads the loader at run time (BACKENDS).

**Ruling: a SPIR-V kernel leaves sub-group size to the Intel driver unless the kernel requests
one.** Forcing `SubgroupSize 32` on every kernel causes register spills and can fail compilation on
Intel Xe and Xe2 GPUs whose native SIMD width is 16. The device pass therefore omits the
`SubgroupSize` execution mode by default so Intel's compiler picks 16 or 32 per kernel, and emits
`SubgroupSize` only when the kernel specifies `sub_group_size<N>` through kernel properties
(DEVICE_LIBRARY, EXTENSIONS).

The target's name is `spir64`, DPC++'s, which sushiblas's target list names today. The image holds
the SPIR-V module under the payload kind `SPRV`. COMPILATION phase 7 builds the target.
