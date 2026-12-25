# Portable code

How far one binary of SushiSYCL can run on a GPU nobody named when it was built, and what a compiler
inside the running program, in the manner of AdaptiveCpp, would add. The owner asked on 2026-12-25.
Device-agnostic has three meanings here, each harder than the one before: one binary that runs on
every supported GPU, one parse of the source for all of them, and code generated in the running
program for the device it finds.

## What a binary does today on a GPU it does not name

| Vendor | What the image holds | On another GPU of the vendor |
| --- | --- | --- |
| NVIDIA | A cubin and PTX per architecture | The driver compiles the PTX for any GPU of the same or a higher compute capability |
| Intel | One SPIR-V module | The driver compiles it for every GPU |
| AMD | A code object per architecture | Nothing runs |

So NVIDIA and Intel are covered with the compiler their display driver already holds, and AMD is
the gap. A binary with `nvidia_gpu_sm_75`, `spir64` and `host` runs on the owner's `sm_86` card. Its
134 kernel test cases passed there from PTX on 2026-12-25. `spir64` has not run on an Intel GPU.

## Measured: PTX the driver compiles

SushiSYCL's kernel tests on the RTX 3080 Ti under Windows, driver 621.47, Debug build, nine test
programs of 134 cases. The time is the sum over the programs, without the start of the process.

| Code in the image | The driver's cache | Time |
| --- | --- | --- |
| Cubin for `sm_86` | Off | 2.50 s, 2.55 s |
| PTX for `sm_75` | Filled | 2.66 s |
| PTX for `sm_75` | Off | 26.6 s |

The four runs of the largest program took 5.8 to 6.5 s each without the cache and 0.3 to 0.5 s with a
cubin. The filled cache held 6.6 MB. So a program pays once per machine and once more after each
driver update, which empties the cache, and then runs at the speed of a cubin's load. The speed of
the kernels themselves was not compared.

A program can choose when it pays. `get_kernel_bundle<bundle_state::executable>` loads each kernel
on each device it names, so a loading screen can call it.

## Literature review

- **AdaptiveCpp's generic flow** (Alpay and Heuveline, "One Pass to Bind Them", IWOCL 2023,
  [doi:10.1145/3585341.3585351](https://doi.org/10.1145/3585341.3585351),
  [slides](https://www.iwocl.org/wp-content/uploads/iwocl-2023-Aksel-Alpay-2566.pdf)). One parse
  gives host code and LLVM IR of the kernels. The runtime turns the IR into PTX, AMD code, SPIR-V or
  CPU code by linking a bitcode library per target. The compile costs about 20 % more than a clang
  compile for the host alone, where a binary for every device takes about 40 passes with a pass per
  device. The generic code ran within -13 % to +27 % of the other flows.
- **What the run-time compile gives back** ([AdaptiveCpp's performance
  guide](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/doc/performance.md), [IWOCL 2025
  slides](https://www.iwocl.org/wp-content/uploads/iwocl-2025-aksel-alpay-adaptivity-in-adaptivecpp.pdf)).
  A kernel is compiled again with the values it is launched with as constants, and the result is kept
  on disk. The authors report a geometric mean 30 % above CUDA, 44 % above HIP and 23 % above
  oneAPI once no compile is left, and a slower first run. The first run is the price of every
  installation.
- **AdaptiveCpp on Windows** ([installation](https://github.com/AdaptiveCpp/AdaptiveCpp/blob/develop/doc/installing.md))
  is called experimental and needs an LLVM built with AdaptiveCpp linked into it.
- **DPC++** can compile embedded IR in the running program for AMD and NVIDIA
  (`SYCL_JIT_AMDGCN_PTX_KERNELS`, off by default,
  [environment variables](https://intel.github.io/llvm/EnvironmentVariables.html)). The library that
  does it, `sycl-jit.dll`, takes 192 MB in the nightly on the owner's machine.
- **AMD's generic processors** ([AMDGPU usage](https://llvm.org/docs/AMDGPUUsage.html)).
  `gfx10-1-generic` runs on `gfx1010` to `gfx1013`, `gfx10-3-generic` on `gfx1030` to `gfx1036`,
  `gfx11-generic` on `gfx1100` to `gfx1103` and `gfx1150` to `gfx1154`, `gfx12-generic` on `gfx1200`
  and `gfx1201`. They need code object version 6 and "may not perform as well". LLVM lists no
  restriction for `gfx10-3-generic` and `gfx12-generic`, and several for the other two.
- **AMD's SPIR-V** ([ROCm](https://rocm.docs.amd.com/projects/llvm-project/en/latest/conceptual/spirv.html),
  [ROCm blog](https://rocm.blogs.amd.com/software-tools-optimization/spir-v-rocm/README.html)).
  `amdgcnspirv` is one module for every AMD GPU, finished on the user's machine by `amd_comgr` and
  cached. The pages describe Linux and say nothing of Windows.
- **NVIDIA's PTX** ([CUDA platform](https://docs.nvidia.com/cuda/cuda-programming-guide/01-introduction/cuda-platform.html),
  [environment variables](https://docs.nvidia.com/cuda/cuda-programming-guide/05-appendices/environment-variables.html))
  is compiled by the display driver and cached, up to 1 GiB by default.

## First level: one binary for every GPU

**Proposed: a portable binary is a list of targets, and the drivers finish it.** Six entries reach
every GPU SushiSYCL supports: one `nvidia_gpu_sm_<NN>` as low as the program's oldest card, the four
generic AMD targets and `spir64`, with `host` beside them. SushiBLAS's preset `release-all` holds 28
targets today, 14 of them RDNA architectures that the four generic targets cover. Each target
compiles every device source again, so the list decides the build time.

Nothing is added to the user's machine, and the list needs no new option of the driver. A consumer
names it, as SushiBLAS's presets do. Known architectures can stand beside the portable ones, and the
runtime takes the native code first, which it does for NVIDIA today.

The missing part is AMD: the generic names, code object version 6 for them, and the choice of a
generic object after the native one in the `hip` plugin. Phase 9 builds it. Whether the HIP runtime
of AMD's Windows driver loads version 6 is not documented where this review looked. The owner's
Radeon answers it after a driver update.

**What it costs in speed.** A kernel that chooses instructions by `__SYCL_CUDA_ARCH__` is compiled
for the capability in the list. Five headers of SushiBLAS do, for the tensor cores of `sm_75` and
`sm_80` and the asynchronous copies of `sm_80`. From an `sm_75` image an `sm_86` card runs the older
path. SushiBLAS therefore keeps native targets for the cards it is tuned for, and the portable ones
carry the rest.

## Second level: one parse for every GPU

A device pass spends nine tenths of its time reading headers (page COMPILE_SPEED), and each GPU
target reads them again. Two targets that share the parse would save that part of the second. The
driver would still finish the code at build time, so the user's machine is as it was.

Four things stand between the present passes and one shared pass:

1. **The primitives are chosen by the preprocessor.** `__SUSHISYCL_TARGET_HEADER__` includes one of
   four target modules, and seven headers hold inline assembly or builtins of a vendor. A shared pass
   needs them as functions without a body, which a bitcode library per target supplies at lowering.
2. **Values of the target are constants of the source.** `CurrentTarget`'s members decide `if
   constexpr` branches, which a shared pass cannot take. They would become constants of the IR.
3. **LLVM IR is not neutral.** The triple, the data layout, the address spaces and the form of a
   kernel's parameters differ per target. One pass has to write a form that each lowering rewrites.
4. **No tool at hand holds all three code generators.** The clang 23 nightly has NVIDIA's and
   SPIR-V's and lacks AMD's; ROCm's clang finishes AMD code today.

The gain is bounded. With precompiled headers the kernel tests build in 22 to 25 s for the host and
in 65 to 75 s for the host and three GPUs, and only part of the difference is the parse. A consumer
that builds for one GPU gains nothing. Phase 10 measures one parse against three on real sources
before anything is built on it.

## Third level: a compiler in the running program

This is AdaptiveCpp's generic flow. It takes the second level first, since the same neutral IR is what
the program would carry, and adds three things: a library with LLVM's code generators beside every
program, a cache on disk, and a first run that compiles. It gives two that the first level lacks. A
GPU family that takes no older code, such as a new one of AMD, works without a new build, and a
kernel can be compiled for the values it is launched with.

Nothing found here rules it out on Windows. AdaptiveCpp's obstacle there is its plugin inside clang,
and SushiSYCL has none: its front end writes LLVM code for AMD and Intel already. The size is the plain cost.
DPC++'s library takes 192 MB, clang included, and AMD's `amd_comgr.dll` 105 MB. An engine would ship
one of that order to save list entries that its build machine can pay.

**Proposed: ahead-of-time code stays the default, and a run-time compiler is a plugin if it comes.** A
binary without the plugin loses nothing. The plugin would be a payload kind for the IR and one
library the runtime opens when no other code fits, in the way it opens a backend. The runtime itself
links no LLVM. It gets a phase only if phase 10 takes the route and a consumer needs what the first
level cannot give, such as kernels specialised on launch values that measure faster in sushiblas.
