# First release

**Status:** Open — phases 1-7 to be verified
**About:** What v0.1.0 contains and how it is accepted: every SYCL repository of the stack builds, passes its tests and keeps its speed on SushiSYCL
**Modules:** none

## Problem

The owner's requirement for v0.1.0 is that every SYCL repository of the Sushi stack works on
SushiSYCL and is stable there. Four repositories use SYCL: sushiruntime, sushiblas, sushiai and
sushiengine. Today they build only with intel-llvm's `clang++ -fsycl`, through the toolchain
registry of sushicore, which knows `intel-llvm`, `adaptivecpp` and `oneapi`. Their sources are
C++17, and SushiSYCL's headers are C++26. Their tests run on a CPU device in CI and on the
RTX 3080 Ti on the owner's machine; sushiruntime and sushiblas record benchmarks against which a
new SYCL implementation will be read.

"Works" and "stable" need a definition that a run can check, and the work spans five repositories
whose order is fixed by their dependencies.

## Solution

**v0.1.0 is the release at which all of the following hold, each shown by a recorded run.**

1. **SushiSYCL passes its own tests.** `sy test` passes its small and medium tests on Windows and
   Linux in CI, on the host device, and `sy test --label large` passes on the RTX 3080 Ti of the
   owner's machine, since no CI runner has the GPU.
2. **The stack can choose it.** sushicore's toolchain registry offers `sushisycl`, provisioned and
   selected the way `intel-llvm` is, and each consumer's CLI builds with it.
3. **Every consumer builds.** sushiruntime, sushiblas, sushiai and sushiengine build with no error
   under SushiSYCL, on Windows and Linux, with `nvidia_gpu_sm_86` and `host` as targets.
4. **Every consumer's tests pass.** Their small and medium tests pass on the host device on both
   systems, and their large tests pass on the RTX 3080 Ti.
5. **They are stable.** Each consumer's small and medium suite passes `<cli> test --repeat 10` on
   Windows and Linux, and its large suite `<cli> test --label large --repeat 3` on the RTX 3080 Ti.
   `--repeat` stops at the first failure, and a test that fails once is a defect, never a flake to
   retry.
6. **They keep their speed.** sushiruntime's `graph_runtimes` comparison and sushiblas's GEMM
   benchmark run twice on each toolchain, on the same machine in one session. A row passes when its
   SushiSYCL median is at most its intel-llvm median plus the difference between the two intel-llvm
   runs of that row. Each consumer also builds clean twice per toolchain in that session, and the
   same rule reads the build times. SushiSYCL's own launch benchmark (API phase 7) runs twice in
   that session, and the direct launch passes when its median exceeds the bare `cuLaunchKernel`
   loop's median by at most 5% of that median.
7. **intel-llvm keeps working.** No consumer drops its intel-llvm build to adopt SushiSYCL; both
   toolchains build and pass the small and medium tests in each consumer's CI.

The command and output of every run go in the `REPORT.md` of the release's work folder under
`docs/agent/`, which the release proposal cites. A row that fails criterion 6 is a backlog entry
that blocks the release, and its fix is a `perf` change with numbers.

**What v0.1.0 contains.** COMPILATION phases 1 to 4, DEVICE_LIBRARY phases 1 to 3, API phases 1
to 7, RUNTIME phases 1 to 4, BACKENDS phases 1 and 2, GRAPH phases 1 and 2, and EXTENSIONS phases 1
to 4: the `sushisycl++` driver with the `nvidia_gpu_sm_<NN>` and `host` targets, the device library
on both, the direct interface and the SYCL interface of API's table over it, the runtime, the `cuda` and `host` plugins, the graph
extension and the extensions EXTENSIONS lists. DEVICE_LIBRARY phase 4 comes after v0.1.0.

**What v0.1.0 leaves out.** Buffers, accessors other than `local_accessor`, images, kernel
bundles, specialization constants, native interoperation, backends other than `cuda` and `host`,
SPIR-V, compiler-based barrier lowering on the host, an upstream clang front end, macOS, and any
claim of SYCL conformance.

**The consumers change where they name an implementation.** Their code that tests
`SYCL_IMPLEMENTATION_*` gains a SushiSYCL branch; sushiruntime tests `SUSHISYCL_EXT_EXTERNAL_MEMORY`
beside `SYCL_EXT_ONEAPI_BINDLESS_IMAGES`; sushiblas's default device targets follow the toolchain.
Under SushiSYCL each consumer compiles as C++26, and its C++17 sources must compile in that mode;
that ruling waits on the owner (B-6).
Each change is work in the consumer's own backlog, cited here by its ID once filed.

## Literature review

- **Semantic Versioning 2.0.0** ([semver.org](https://semver.org/)): before 1.0.0 anything may
  change, and the stack's versioning rules make a breaking change before 1.0.0 a minor bump. v0.1.0
  promises the consumers a working implementation, and no stability of the interface beyond what
  the SYCL specification itself fixes.
- **SYCL-CTS** ([Khronos](https://github.com/KhronosGroup/SYCL-CTS)) is how an implementation
  shows conformance. Most of its tests use buffers and accessors, which v0.1.0 leaves out, so
  v0.1.0 claims none and is accepted by its consumers' suites instead.
- **SYCL-Bench** (Lal et al., Euro-Par 2020) and **SYCL-Bench 2020** (Crisci et al., IWOCL 2024)
  give an outside measure of runtime overhead. They are run against both toolchains for the release
  report and gate nothing.
- **sushiruntime's own comparison** (`docs/reference/BENCHMARKS.md` there) runs its whole table
  twice with one build and reports how far the medians move between the runs. Criterion 6 takes the
  same method: a gap counts only when it exceeds what a second run of the same build moves.

## Design

### Order of the work

The repositories depend on each other in tiers, so they adopt SushiSYCL lowest first, each in its
own upgrade commit, and none runs against unreleased work of another:

| Step | Repository | Work |
| --- | --- | --- |
| 1 | sushisycl | The phases v0.1.0 contains; its own tests pass |
| 2 | sushicore | The `sushisycl` toolchain in the registry, after its toolchain tables are made one |
| 3 | sushiruntime | Toolchain selection, implementation branches, the external memory macro, C++26 |
| 4 | sushiblas | Toolchain selection, device targets, C++26 |
| 5 | sushiai | Toolchain selection, C++26 |
| 6 | sushiengine | Toolchain selection, C++26, the `script_device` load and unload test |
| 7 | all | Stability runs, the performance comparison, the release |

sushicore's registry repeats the table of toolchains in several files today; making it one table
comes before adding a fourth entry, so the fourth is one row.

### The release

The release follows `versioning-and-release`: the owner approves the tag. The release report
holds the output of every criterion's run.

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | sushicore offers the sushisycl toolchain from one toolchain table | planned |
| 2 | sushiruntime builds and passes its tests on SushiSYCL | planned |
| 3 | sushiblas builds and passes its tests on SushiSYCL | planned |
| 4 | sushiai builds and passes its tests on SushiSYCL | planned |
| 5 | sushiengine builds and passes its tests on SushiSYCL, the script_device load and unload included | planned |
| 6 | The performance comparison and the clean-build times meet criterion 6 | planned |
| 7 | The stability runs pass and v0.1.0 is tagged | planned |

## Open questions

1. Do the consumers move to C++26 for every toolchain, or only under SushiSYCL? Compiling C++17
   sources as C++26 under one toolchain and C++17 under another keeps two dialects alive.
2. Which CI runner runs the consumers' SushiSYCL builds, and does it need the CUDA toolkit to
   build the `cuda` plugin? BACKENDS Open question 2 asks the same.
