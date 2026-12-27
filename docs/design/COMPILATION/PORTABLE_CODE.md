# Portable code

How far one binary of SushiSYCL can run on a GPU nobody named when it was built, and what a compiler
inside the running program, in the manner of AdaptiveCpp, would add. The owner asked on 2026-12-25.
Device-agnostic has three meanings here, each harder than the one before: one binary that runs on
every supported GPU, one parse of the source for all of them, and code generated in the running
program for the device it finds.

## The goal

The owner decided on 2026-12-26 that SushiSYCL is to be hardware-agnostic and the fastest at it. A
build can be checked against that in four points:

1. **One binary runs on every GPU SushiSYCL supports,** whether its list names the GPU or not.
2. **Kernels run at least as fast as DPC++'s** on a GPU the list names. FIRST_RELEASE phase 6
   measures it with sushiblas. On an RTX 3080 Ti each of its six benchmark programs takes 0.86 to
   0.98 of DPC++'s device time in the geometric mean of its rows. The point is not reached: single
   rows are slower. A `trsm` in one block over a 4096 x 4096 `double` matrix takes 1.25 times as long
   by the wall clock, and a `trsv` of a column-major 4096 x 4096 `float` matrix about a tenth longer.
   No other GPU has been measured.
3. **A user waits for a compile once, at the installation.** Code a driver finishes is finished once
   per machine, and kept.
4. **A build takes at most as long as DPC++'s** for the same list of targets (page COMPILE_SPEED).

**Ruling: a GPU takes the first of three kinds of code that fits it.** Native code comes first,
compiled for its architecture at build time. Kept code comes second: portable code that the driver of
this machine has finished once, stored on disk. Portable code comes last, and what the driver makes of
it is kept from then on. So a tuned GPU loses nothing to the portable entries beside its own, and a
GPU nobody named pays once.

| Vendor | Native | Portable | Kept |
| --- | --- | --- | --- |
| NVIDIA | A cubin per compute capability | PTX, for the same capability and higher ones | Phase 12, the cubin that `cuLinkComplete` returns |
| Intel | None | One SPIR-V module for every GPU | Phase 12, the binary that `zeModuleGetNativeBinary` returns |
| AMD | A code object per architecture | A code object per family (phase 9) | Nothing to keep, both are machine code |

## Where a build's program runs

The owner decided on 2026-12-26 that a build has two purposes, that no one types which one it has,
and that a person can still override it.

| | `this-machine` | `any-machine` |
| --- | --- | --- |
| Compiled for | `host` and the GPUs of the machine that builds | `host`, the portable targets, and each card the project is tuned for |
| Portable targets | None | `nvidia_gpu_sm_75-generic`, the four generic AMD targets, `spir64` |
| An NVIDIA card's code | PTX alone if phase 11 finds it faster over a day's work, else a cubin | A cubin for a tuned card, PTX for the others |
| Taken by | Building, testing and running on the machine | A package that is given away |

**Ruling: the words change the targets and nothing else.** Kernels are optimised and rounded the same
in both, so a test checks the arithmetic a user gets. The names were chosen for that too. `-fast`
relaxes arithmetic in other compilers, and `native` is SushiEngine's thread-pool backend.

**In the driver** both words stand in `-fsycl-targets=`, alone or beside names, as in
`-fsycl-targets=any-machine,nvidia_gpu_sm_86`. Each target module states its own entries for a word
behind `DeviceTarget`, so a new vendor adds its share without a change to the driver.
`--expand-targets` prints what a list stands for on this machine. `--print-targets` is clang's own
option and prints something else.

**Ruling: the runtime's plugins name the GPUs of `this-machine`.** They are what a program will run
on, with their floors for a driver and an architecture, so nothing is compiled for a GPU the runtime
then refuses. `sushisycl++` loads them for that word alone. It holds no code of a backend, because a
changed driver compiles every object again, and it loads no SushiLog, which each compile would pay
for. The plugin loader therefore tells a report what it did, and the runtime logs that report.

A GPU of this machine whose tools are missing is left out with a note: a Radeon inside a processor
should not stop the build for the card beside it. `any-machine` promises every GPU, so there a
missing tool stops the compile.

The package test compiles one program per word. On 2026-12-26 both ran on the RTX 3080 Ti, the one for
`any-machine` from the PTX of `sm_75`, and `this-machine` stood for `host` and `nvidia_gpu_sm_86` there.
The Radeon of that machine was left out, because its driver is older than the hip plugin asks for.

**Ruling: CMake asks once, and compile lines hold names of architectures.** The package expands the
words when a tree is configured. Asking the GPU driver in every compile would cost each of them, and a
line that says `this-machine` would let a compiler cache hand the code of one card to another. A
machine without a GPU gets `host` and a line that says so.

**Above the driver** the choice is one rule for every Sushi CLI, and sushicore holds it. From weak to
strong: what the command is for, the key `runs_on` of the CLI's settings, `SUSHI_RUNS_ON`, and
`--runs-on`. A list of targets that somebody writes out wins over all four. Which devices of the
machine count is sushicore's topic on device selection.

## What a binary does on a GPU it does not name

The driver of NVIDIA compiles the PTX of a lower capability, and Intel's compiles SPIR-V, each with
the compiler the display driver holds. AMD's has none that SushiSYCL can hand code to, so its generic
architectures cover the families. A binary with `nvidia_gpu_sm_75`, `spir64` and `host` runs on the owner's `sm_86` card. Its
134 kernel test cases passed there from PTX on 2026-12-25. `spir64` has not run on an Intel GPU.

## GPUs left out

**Ruling: older GPUs stay a limit for now.** The owner decided it on 2026-12-26; a program runs on the
CPU where it finds none of the GPUs above. What each group would need:

| GPUs | What stands in the way |
| --- | --- |
| GeForce GTX 900 and 10 (`sm_52`, `sm_61`) | PTX has no memory order before `sm_70`. LLVM refuses an ordered load or store there and drops the order of an ordered `fetch_add` without a word, so the device library has to set `membar` itself |
| Vega and Instinct (`gfx9*`) | They run waves of 64 alone and the kernels are written for 32. AMD's compiler has a generic `gfx9` target. Whether the HIP of AMD's Windows driver for Vega is new enough was not found out |
| Intel before Gen12 | The SPIR-V fits, but Intel moved them to a driver branch of its own, which looks older than Level Zero 1.7 |

Kernels with `half`, `double`, group functions and relaxed atomics compiled for `sm_52` and `sm_61` in a
trial on that day, and `ptxas` of CUDA 12.6 took the PTX. CUDA 13 compiles for neither.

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
  restriction for `gfx10-3-generic` and `gfx12-generic`, and several for the other two. ROCm's
  [page on portability](https://rocm.docs.amd.com/projects/llvm-project/en/latest/conceptual/code-portability.html)
  says they are defined so that no significant difference in speed remains.
- **Code a driver hands back.** [`cuLinkComplete`](https://docs.nvidia.com/cuda/archive/13.3.1/cuda-driver-api/group__CUDA__MODULE.html)
  returns the cubin it made, which `cuModuleLoadData` takes again. Level Zero has
  `zeModuleGetNativeBinary`. Whether an Intel binary outlives a driver update was not found in its
  specification.
- **AMD's SPIR-V** ([ROCm](https://rocm.docs.amd.com/projects/llvm-project/en/latest/conceptual/spirv.html),
  [ROCm blog](https://rocm.blogs.amd.com/software-tools-optimization/spir-v-rocm/README.html)).
  `amdgcnspirv` is one module for every AMD GPU, finished on the user's machine by `amd_comgr` and
  cached. The pages describe Linux and say nothing of Windows.
- **NVIDIA's PTX** ([CUDA platform](https://docs.nvidia.com/cuda/cuda-programming-guide/01-introduction/cuda-platform.html),
  [environment variables](https://docs.nvidia.com/cuda/cuda-programming-guide/05-appendices/environment-variables.html))
  is compiled by the display driver and cached, up to 1 GiB by default.

## First level: one binary for every GPU

**Proposed: a portable binary is a list of targets, and the drivers finish it.** Six entries reach
every GPU SushiSYCL supports: one `nvidia_gpu_sm_<NN>-generic` as low as the program's oldest card,
the four generic AMD targets and `spir64`, with `host` beside them. SushiBLAS's preset `release-all`
holds 28 targets today, 14 of them RDNA architectures that the four generic targets cover. Each
target compiles every device source again, so the list decides the build time.

Nothing is added to the user's machine. The word `any-machine` stands for the list, so no consumer
keeps one of its own. Known architectures can stand beside the portable ones, and the
runtime takes the native code first, which it does for NVIDIA today.

AMD's part is phase 9: the generic names, code object version 6 for them, and the choice of a generic
object after the native one in the `hip` plugin. The table of families is one header,
`amdgcn_generic_architectures.hpp`, which the compiler and the plugin both read. A kernel in generic
code sees the architecture number of the oldest GPU of the family, so a test for "at least" holds on
every member. Whether the HIP runtime of AMD's Windows driver loads version 6 is not documented where
this review looked. The owner's Radeon answers it after a driver update.

**PTX needs no cubin beside it.** An entry whose only purpose is to reach other GPUs is compiled by
the driver anyway, so `ptxas` and the cubin are waste there. The entry `nvidia_gpu_sm_<NN>-generic`
therefore holds PTX alone (phase 11), under the suffix the AMD families have. The same choice may
shorten Debug builds: `trsm.cpp` of sushiblas has 148 kernels, a test launches few of them, and
`ptxas` takes about 20 s of `run_product_f32.cpp`. The driver then compiles the modules a test
loads. The first run of a test pays for it, so phase 11 measures a build and two test runs both ways
before Debug takes it.

**Kept code is the program's own.** Today the driver's cache keeps what it compiled from PTX, and a
driver update empties it. The plugin keeps the finished code itself, in a folder of the user's cache,
under a digest of the portable code, the architecture and, where the code depends on it, the version
of the driver. A file that does not fit its digest or its version is dropped and written again. The
folder has a limit in size. `get_kernel_bundle` finishes and keeps every kernel it names, so an
installer or a loading screen can call it. Phase 12 builds this in a module below the `cuda` and
`level_zero` plugins, and only if a trial shows what a kept cubin saves over the driver's cache.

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
links no LLVM.

The one thing it gives that the first level cannot is a kernel compiled for the values it is launched
with. Phase 13 measures that without building any of it: one GEMM kernel of sushiblas with its extents
and strides as constants of the source, beside the same kernel that reads them at launch. If the
difference on the GPU is small, the plugin is dropped, and otherwise it gets a phase.
