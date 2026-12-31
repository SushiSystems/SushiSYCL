# First release

**Status:** Open — phases 5 and 7 to be verified
**About:** What v0.1.0 contains and how it is accepted: sushiruntime, sushiblas and sushiai build, pass their tests and keep their speed on SushiSYCL, and sushiengine follows
**Modules:** none

## Problem

The owner's requirement for v0.1.0 is that every SYCL repository of the Sushi stack works on
SushiSYCL and is stable there, on Windows and Linux, in every language mode from C++17 to C++26,
with buffers beside USM and with memory and semaphores shared with Vulkan. Four repositories use
SYCL: sushiruntime, sushiblas, sushiai and sushiengine. They choose a toolchain through the
registry of sushicore, which knows `intel-llvm`, `adaptivecpp`, `oneapi` and `sushisycl`, and
`intel-llvm` is their default. Their sources are C++17, while SushiSYCL is implemented in C++26 and
requires full C++26 compatibility without forcing C++17 consumers off C++17. Their tests run on a
CPU device in CI and on the RTX 3080 Ti on the owner's machine; sushiruntime and sushiblas record
benchmarks against which a new SYCL implementation will be read.

"Works" and "stable" need a definition that a run can check, and the work spans five repositories
whose order is fixed by their dependencies.

## Solution

**v0.1.0 is the release at which all of the following hold, each shown by a recorded run.**

1. **SushiSYCL passes its own tests in every language mode.** `sy test` passes its small and medium
   tests on Windows and Linux in CI, on the host device. Across host and NVPTX passes, every public
   header compiles in C++17, C++20, C++23 and C++26, the kernel tests run in C++17 and C++26, and
   one program links sources of different modes against the C++26 runtime. `sy test --label large`
   passes on the RTX 3080 Ti on Windows, since no CI runner has the GPU, the exchange of memory and
   a timeline semaphore with Vulkan included. No consumer's suite covers buffers yet, so the buffer
   and accessor tests of SYCL-CTS that need no left-out feature pass on the host device and on the
   RTX 3080 Ti, and the release report lists the tests set aside and the feature each one needs.
   Linux CUDA (`libcuda.so.1`, POSIX opaque-FD `external_memory`) and physical two-GPU `peer_access`
   transfer remain unverified on the Windows single-GPU machine unless WSL2 passes the probe in Open
   question 1; the release report names each of them as unverified (BACKENDS, EXTENSIONS).
2. **The stack can choose it.** sushicore's toolchain registry offers `sushisycl`, provisioned and
   selected the way `intel-llvm` is, and each consumer's CLI builds with it.
3. **Every consumer builds.** sushiruntime, sushiblas, sushiai and sushiengine build with no error
   under SushiSYCL in C++17 mode, on Windows and Linux, with `nvidia_gpu_sm_86` and `host` as
   targets.
4. **Every consumer's tests pass.** Their small and medium tests pass on the host device on both
   systems, and their large tests pass on the RTX 3080 Ti on Windows.
5. **They are stable.** Each consumer's small and medium suite passes `<cli> test --repeat 10` on
   Windows and Linux, and its large suite `<cli> test --label large --repeat 3` on the RTX 3080 Ti.
   `--repeat` stops at the first failure, and a test that fails once is a defect, never a flake to
   retry.
6. **They keep their speed.** sushiruntime's `graph_runtimes` comparison and sushiblas's GEMM
   benchmark run one warm-up plus five measured runs on each toolchain, on the same machine in one
   session. A row passes when its SushiSYCL median is at most its intel-llvm median plus the greater
   of the intel-llvm interquartile range (IQR) and 2% of the intel-llvm median, preventing both
   sub-percent clock jitter from causing false failures and a single background spike from hiding a
   regression. Each consumer also runs three clean **Release** builds per toolchain in that session
   under the same `max(IQR, 2%)` rule; Debug clean-build times are recorded for information only,
   since SushiSYCL compiles device code at `-O3` with `ptxas -O3` in Debug while intel-llvm compiles
   Debug device code at `-O0` (COMPILATION, page CODE_GENERATION). SushiSYCL's own launch benchmark
   (API, page DIRECT) runs five times in that session, and the core launch path passes when its
   median exceeds the bare `cuLaunchKernel` loop's median by at most 5% of that median; the SYCL
   ways to launch are reported beside it.
7. **intel-llvm keeps working.** No consumer drops its intel-llvm build to adopt SushiSYCL; both
   toolchains build and pass the small and medium tests in each consumer's CI.

The command, the date and the result of every run go in the message of the commit that sets the
state of the phase, and the release proposal cites them. A row that fails criterion 6 is a backlog
entry that blocks the release, and its fix is a `perf` change with numbers.

**v0.1.0 ships with rows that fail criterion 6.** The owner accepted two of `graph_runtimes` on
2026-12-30, and twelve and then three more of sushiblas's GEMM benchmark on 2026-12-31, as known
limitations, for these rows and this release alone; the criterion stands as written for every other row. The release report
lists them as failed. In the complete `graph_runtimes` run of 2026-12-30 on the RTX 3080 Ti, 80 of
82 rows passed. It ran on the code of v0.0.4 and not again on that of v0.1.0, for which the owner asked
for no more repeated runs on 2026-12-31. The other two:

| Row, median per step | SushiSYCL | intel-llvm | Limit |
| --- | --- | --- | --- |
| `fan_out replay each 16` | 16.54 µs | 15.06 µs | 15.36 µs |
| `fan_out scheduler each 16` | 250.0 µs | 181.3 µs | 224.2 µs |

No change to SushiSYCL or SushiRuntime that would settle either row is known. B-13 holds what was
measured to find one, and stays open.

**sushiblas's GEMM benchmark is over the limit in 7 of 77 rows.** The complete run of
`benchmark_gemm` with the orders 1024, 2048 and 4096 that counts is that of 2026-12-31 on the code of
v0.1.0. The card had no other work. Its geometric mean is 0.972 of intel-llvm's time. The rows over the
limit, medians in ms:

| Row | SushiSYCL | intel-llvm | Limit | Ratio |
| --- | --- | --- | --- | --- |
| ColumnMajor deep 256x1152x11552 `FLOAT32` | 0.570 | 0.527 | 0.538 | 1.082 |
| RowMajor deep 64x288x184832 `FLOAT32` | 0.525 | 0.487 | 0.498 | 1.078 |
| ColumnMajor deep 64x288x184832 `FLOAT32` | 0.814 | 0.768 | 0.783 | 1.061 |
| RowMajor YOLOv4 F 2888x512x2304 `FLOAT32` | 0.571 | 0.556 | 0.567 | 1.029 |
| ColumnMajor strided 256x2304x1352 `HALF` | 0.0942 | 0.0921 | 0.0940 | 1.023 |
| RowMajor YOLOv4 dW 256x2304x2888 `FLOAT32` | 0.2089 | 0.2043 | 0.2084 | 1.023 |
| ColumnMajor deep 512x2304x2888 `HALF` | 0.2007 | 0.1966 | 0.2005 | 1.021 |

The owner accepted twelve rows after the run of v0.0.4. Four of the seven are among them: the first
two, YOLOv4 F and the last one. The other three were within the limit then. ColumnMajor deep 64x288 is
4% over it, and in three comparisons of three rounds each, earlier on the same day, it took 0.99 to
1.01 of intel-llvm's time. The other two are 0.2% over it. The owner accepted these three on
2026-12-31, after this run. Four of the twelve were `HALF` rows with 64 rows, up to 1.148 of
intel-llvm's time; they are within the limit with the speed changes of v0.1.0 (COMPILATION, page
CODE_GENERATION). A second run of intel-llvm's own program is over the limits of its first in 4 of
the 77 rows. B-14 holds the seven rows and stays open.

**The launch benchmark meets its limit.** In five runs on 2026-12-31 on the code of v0.1.0 the bare
`cuLaunchKernel` loop and the core path both returned after 4.44 µs in the median; the core path may
take 5% more. The largest difference in any single run was 3.7%. The SYCL ways took 4.39 to 4.41 µs, and
5.11 with an accessor.

**v0.1.0 needs neither the clean-build comparison nor sushiengine.** The owner took both out of this
release on 2026-12-31: the clean Release builds of criterion 6, and sushiengine's part of criteria 3
to 5. Phase 5 stays open.

**Where sushiengine stands.** The Release tree of 2026-12-28 on the owner's Windows machine compiles
whole on a SushiSYCL from before v0.0.2. Some of its tests fail there. sushiengine's own pages hold them,
and none has been traced to the toolchain or away from it. No released SushiSYCL has built
sushiengine, and Linux has not either.

**What v0.1.0 contains.** COMPILATION phases 1 to 5, 8 and 14, DEVICE_LIBRARY phases 1 to 3, API
phases 1 to 7, RUNTIME phases 1 to 4, BACKENDS phases 1 and 2, GRAPH phases 1 and 2, and EXTENSIONS
phases 1 to 4: the `sushisycl++` driver with the `nvidia_gpu_sm_<NN>` and `host` targets, the device
library on both, the `direct` launch and work-group layer, the SYCL interface over it (including
buffers and accessors, `get_kernel_id`, `get_kernel_bundle<bundle_state::executable>` and
`max_num_work_groups`), the runtime, the `cuda` and `host` plugins, the graph extension and the
extensions EXTENSIONS lists, external semaphores among them. The AMD and Intel targets are written,
and v0.1.0 promises nothing about them until a GPU of each maker has run their tests: COMPILATION
phases 6, 7 and 9, DEVICE_LIBRARY phases 4 and 5, BACKENDS phases 3 and 4 (COMPILATION, pages
AMD_TOOLS and INTEL_TOOLS).

**What v0.1.0 leaves out.** Images and samplers, non-executable kernel bundles (`input`/`object`,
`compile`, `link`, `build`, `use_kernel_bundle`), specialization constants, native handles
(`get_native`, `make_*`, `interop_handle`), `sycl::stream`, `ext::oneapi::bfloat16`,
`group_barrier(root_group)`, `host_task` and accessors inside graphs, the split headers of revision
13 (API phase 8), macOS, and any claim of SYCL conformance.

**The consumers keep C++17 and change only where they name an implementation.** Their code that
tests `SYCL_IMPLEMENTATION_*` gains a SushiSYCL branch; sushiruntime tests
`SUSHISYCL_EXT_EXTERNAL_MEMORY` and `SUSHISYCL_EXT_EXTERNAL_SEMAPHORE` beside
`SYCL_EXT_ONEAPI_BINDLESS_IMAGES`; sushiblas's default device targets follow the toolchain. Because
`<sycl/sycl.hpp>` is written for C++17 through C++26 (API), consumers stay on C++17 under every
toolchain instead of splitting C++17 and C++26 modes across toolchains, while SushiSYCL verifies
full C++26 compatibility in its own suite (criterion 1). sushiruntime, sushiblas and sushiai compile
whole, so none of them needs what v0.1.0 leaves out. A search of sushiengine's sources on 2026-12-30
finds eight files that name anything of `sycl::`. None uses `SYCL_EXTERNAL`, an image or sampler of
SYCL, `sycl::stream`, `bfloat16`, `joint_matrix`, a specialization constant, a native handle, a
kernel bundle, a buffer or an extension. Each consumer edit is work in that
consumer's own backlog, cited here by its ID once filed.

**Where sushiruntime stands.** Its release v0.13.2 builds for `nvidia_gpu_sm_86` and `host` and
passes its tests on the code of SushiSYCL v0.1.0. On 2026-12-31 its small and medium suites passed
ten times in a row in Release on the owner's Windows machine, and its 14 large cases three times in a
row on the RTX 3080 Ti. On v0.0.4, which its own `setup` installs, the small and medium suites passed
ten times in a row in CI too, on `ubuntu-latest` and `windows-latest`, 3,317 cases with 27 skipped.
Five large cases were skipped: one needs two GPUs, and four need an AMD GPU beside the RTX 3080 Ti,
which the runtime does not drive on this machine.

**Where sushiblas stands.** Its Release tree for `nvidia_gpu_sm_86` and `host` builds on Windows on the
code of SushiSYCL v0.1.0, with three kernels changed since its v0.7.2. On 2026-12-31 its small and
medium suites passed on the owner's machine ten times in a row, and its large ones on the RTX 3080 Ti
three times in a row, 127 cases with 138 skipped. Every skipped large case asks for hardware the
machine lacks: AMD's or Intel's matrix units, a packed `HALF` product, a HIP GPU, or a third and a
fourth device. In CI the Release build passed its small and medium tests on v0.0.4, on the host device
of `ubuntu-latest` and `windows-latest`, 19,677 cases with 98 skipped.

**Where sushiai stands.** Its Release tree builds on Windows on SushiSYCL v0.0.4. On 2026-12-31 its
small and medium suites passed on the owner's machine ten times in a row, 12,406 cases with 102
skipped, and in CI once each on `ubuntu-latest` and `windows-latest`. Its large ones passed on the
RTX 3080 Ti: 16 cases without data three times in a row, and once with the model files the workspace
holds, all 43 Darknet cases and those of Ultralytics and YOLOX but one, whose reference file the
workspace lacks. The case `Large_DarknetYolov4Training.TheCostOfOneBatchFallsUnderATenth` gives the
right result and breaks the limit of 30 s on both toolchains, with 55 to 64 s on SushiSYCL and 65 s
on intel-llvm. On the code of v0.1.0 its small and medium tests ran once on Windows, on 2026-12-31: 93
test programs with 12,502 cases, none failed and 102 skipped. Build times of both are in COMPILATION,
page COMPILE_SPEED.

**Where SYCL-CTS stands.** The six categories of criterion 1 ran in Release on Windows on
2026-12-31 on the code of v0.1.0, from the suite's sources of 2026-12-10: `buffer`,
`accessor_basic`, `accessor_generic`, `accessor_placeholder`, `host_accessor` and `local_accessor`. All 2,639 cases pass on the host device
and on the RTX 3080 Ti. No other category of the suite has run. `sy conformance` runs the six, and the
job `conformance` of `ci.yml` runs them on the host device on `ubuntu-latest` and `windows-latest`,
which have no GPU.

| Set aside or changed by `tests/package/conformance/` | Why |
| --- | --- |
| The categories `accessor_legacy` and `image_accessor` | Targets SYCL 2020 deprecated; images |
| One check of `buffer` for `target::constant_buffer` | Deprecated |
| `target::host_buffer` in two sources, now `host_accessor` and `target::host_task` | Deprecated |
| Four uses of `parallel_for_work_group`, now an `nd_range` of one group | Hierarchical kernels are left out |
| The names of deprecated targets, modes and device types in the suite's own output | Not declared |
| Three host tasks of `accessor_generic` that write through an accessor for the device | A fault of the suite: a GPU's memory is no address for the host |
| A kernel name in `accessor_iterator_requirement.cpp` | A fault of the suite: two kernels had one name |

**The consumers' SushiSYCL jobs run on the runners their CI already uses,** GitHub's
`windows-latest` and `ubuntu-latest`. sushiruntime, sushiblas and sushiai have one each; that of
sushiblas builds Release (COMPILATION, page CODE_GENERATION). It compiles for `nvidia_gpu_sm_86` and
`host`, lets the consumer's `setup` fetch SushiSYCL, its clang++ and the NVIDIA tools, keeps them in
a cache, and runs the small and medium tests on the host device; `ptxas` needs no GPU. A configure that leaves a GPU out only warns, so a step looks for the NVIDIA target in
the build file. The input `repeat` runs each test as often as criterion 5 asks. The large tests run
on the RTX 3080 Ti (criterion 4). Decided under the owner's delegation.

## Literature review

- **Semantic Versioning 2.0.0** ([semver.org](https://semver.org/)): before 1.0.0 anything may
  change, and the stack's versioning rules make a breaking change before 1.0.0 a minor bump. v0.1.0
  promises the consumers a working implementation, and no stability of the interface beyond what
  the SYCL specification itself fixes.
- **SYCL-CTS** ([Khronos](https://github.com/KhronosGroup/SYCL-CTS)) is how an implementation shows
  conformance. The specification's full feature set holds every core feature "with no exceptions",
  and v0.1.0 leaves out images, specialization constants and `sycl::stream`, so it claims none. It
  takes the suite's buffer and accessor tests as the check its consumers cannot give (criterion 1).
  The suite is fetched by the command that runs it; the repository holds only the patch of the changes.
- **SYCL-Bench** (Lal et al., Euro-Par 2020) and **SYCL-Bench 2020** (Crisci et al., IWOCL 2024)
  give an outside measure of runtime overhead. They are run against both toolchains for the release
  report and gate nothing.
- **sushiruntime's own comparison** (`docs/reference/BENCHMARKS.md` there) measures median run
  spread within one session. Criterion 6 strengthens that to five measured runs per toolchain after
  warm-up and uses `max(IQR, 2%)` as the tolerance band, avoiding both tiny-noise false failures
  and single-spike false passes.

## Design

### Vertical-slice build order inside sushisycl

Implementation proceeds in four vertical slices across the seven engineering topics, after a spike
that measures the reasons for the work before the work starts:

| Slice | Phases | End-to-end proof |
| --- | --- | --- |
| Spike | FIRST_RELEASE 8 | One USM kernel, compiled by the two `-cc1` passes and `ptxas` and launched with `cuLaunchKernel` on the RTX 3080 Ti under Windows. It reports the launch time and the compile time beside intel-llvm's, and compares the field offsets of a captured lambda between the MSVC host pass and the NVPTX pass |
| A (Host end-to-end) | COMPILATION 1–2, RUNTIME 1–3, DEVICE_LIBRARY 2 (range loop), BACKENDS 1, API 1–2 | First USM range kernel compiles and runs on the host device in C++17, C++26 and C++17-to-C++26 link mode |
| B (NVPTX and CUDA end-to-end) | COMPILATION 3–5 and 8, DEVICE_LIBRARY 1, BACKENDS 2, API 5 | First USM kernel runs on RTX 3080 Ti (Windows), verifying Windows MSVC ABI field offsets and `_Float16` link early; the launch benchmark and the compile speed measurements run here, before the wider surface is built on them |
| C (Full kernel-side and host tasks) | DEVICE_LIBRARY 2 (fibers, barriers, sub-groups, static local), RUNTIME 4, API 3–4, EXTENSIONS 1 | `nd_range`, reductions, barriers, host tasks and failure propagation pass on CPU and GPU |
| D (Buffers, graphs and extensions) | API 6, GRAPH 1–2, EXTENSIONS 2–4, DEVICE_LIBRARY 3 | Buffers pass the SYCL-CTS tests of criterion 1; CUDA graphs with in-place update, `use_root_sync` with executable `kernel_bundle` and `max_num_work_groups`, `joint_matrix`, memory and semaphores shared with Vulkan, and `peer_access` pass |

The spike comes first because the project rests on two claims: that a launch costs no more than
intel-llvm's, and that a source compiles faster. The owner reads its numbers before slice A starts.
Its program was a throwaway; the launch benchmark (API, page DIRECT) measures the real runtime, with
a bare `cuLaunchKernel` loop beside it.

### The spike

One SAXPY kernel over 256 elements, four captures, on the RTX 3080 Ti under Windows with driver
621.47. The SushiSYCL side is a model: the record, the two virtual calls, the context check and the
slot of RUNTIME's launch path, and over it the lock and the event value of a SYCL queue. The
intel-llvm side is the clang 21 toolchain the consumers build with. All ran in one process in turn,
100 samples of 200 launches, twice; the ranges are the medians of the two runs.

| Path | One call | Per launch, 200 launches and their wait |
| --- | --- | --- |
| Bare `cuLaunchKernel` | 3.3 µs | 4.6 to 5.0 µs |
| Core path, model | 3.3 to 3.4 µs | 4.5 to 4.9 µs |
| SYCL layer, model | 3.3 to 3.4 µs | 4.6 to 5.1 µs |
| intel-llvm `nd_launch` | 4.1 to 4.2 µs | 5.5 to 6.4 µs |
| intel-llvm `parallel_for`, `nd_range` | 4.5 to 4.6 µs | 6.4 to 7.2 µs |
| intel-llvm `parallel_for`, `range` | 5.0 µs | 7.0 to 8.4 µs |

intel-llvm sets each capture with a call of its own, and twelve captures in place of four added only
0.14 µs, so that is not what its launch pays for. The driver's own share cannot fall below the bare
loop. A graph pays it once: 100 chained kernels took 1.1 µs each as one CUDA graph and 4.9 µs one by
one, 2.3 against 5.8 µs at 262,144 elements, and 63 against 65 µs at 4,194,304, where the kernel
itself takes the time.

Compile times are in COMPILATION, page COMPILE_SPEED. The spike compiled neither a consumer's kernel
nor a full SYCL header.

### Order of the cross-repository work

Once slices A–D pass, the repositories adopt SushiSYCL lowest first, each in its own upgrade
commit, and none runs against unreleased work of another:

| Step | Repository | Work |
| --- | --- | --- |
| 1 | sushisycl | Slices A–D; small, medium and large tests (Windows RTX 3080 Ti) pass in C++17 and C++26 |
| 2 | sushicore | The `sushisycl` toolchain in the registry, one row of its toolchain table; pre-adoption scan of the four consumers' assumptions |
| 3 | sushiruntime | Toolchain selection, implementation branches, the external memory and semaphore macros |
| 4 | sushiblas | Toolchain selection, device targets; monitor per-TU image duplication across its 249 SYCL units |
| 5 | sushiai | Toolchain selection |
| 6 | sushiengine | Toolchain selection, the `script_device` load and unload test |
| 7 | sushiruntime, sushiblas, sushiai | Stability runs, the five-run performance comparison, the release |

### The release

The release follows `versioning-and-release`: the owner approves the tag. The release report
holds the output of every criterion's run. On 2026-12-30 the owner approved the tags and releases
this work needs in sushisycl, sushicore, sushiruntime, sushiblas and sushiai. Nothing is pushed to
sushiengine; its build and tests on its own branch on the owner's Windows machine come after v0.1.0.

The consumers' runs use a published SushiSYCL, installed by their own `setup`, so the releases come
in this order:

| Step | Release | Why it comes here |
| --- | --- | --- |
| 1 | SushiSYCL v0.0.2 | The first with packages to download |
| 2 | sushicore | Pins v0.0.2 and installs it, with the clang and the NVIDIA tools it needs |
| 3 | SushiSYCL v0.0.3 | Carries the `perf` changes the measurements of criterion 6 led to |
| 4 | sushicore | Pins v0.0.3 |
| 5 | SushiSYCL v0.0.4 | Computes with `std::complex` in kernels on Linux, without which sushiblas does not build there |
| 6 | sushicore | Pins v0.0.4 |
| 7 | SushiSYCL v0.1.0 | sushiruntime, sushiblas and sushiai have passed criteria 3 to 7 on what step 6 installs, but for what the owner accepted or took out and for sushiai's ten runs on Linux, and the first two passed again on its own code |
| 8 | sushicore | Pins v0.1.0 and makes `sushisycl` the default toolchain |
| 9 | sushiruntime, sushiblas, sushiai | Take the default with the new sushicore; their `intel-llvm` CI jobs stay |

## Phases

| Id | Phase | State |
| --- | --- | --- |
| 1 | sushicore offers the sushisycl toolchain from one toolchain table. `setup` installs the release sushicore pins, and a path names a package in its place | verified |
| 2 | sushiruntime builds and passes its tests on SushiSYCL, on Windows and Linux | verified |
| 3 | sushiblas builds and passes its tests on SushiSYCL, on Windows and Linux | verified |
| 4 | sushiai builds and passes its tests on SushiSYCL, on Windows and Linux | verified |
| 5 | sushiengine builds and passes its tests on SushiSYCL, the script_device load and unload included | planned |
| 6 | The performance comparison meets criterion 6 but for the rows the owner accepted, two of sushiruntime's `graph_runtimes` (B-13) and seven of sushiblas's GEMM (B-14), and without the clean builds the owner took out. The launch benchmark passes | verified |
| 7 | The stability runs pass and v0.1.0 is tagged. Missing: the tag, and sushiai's ten runs on Linux, for which the release does not wait | building |
| 8 | The spike, run before slice A: one USM kernel through both passes, ptxas and cuLaunchKernel on the RTX 3080 Ti, its launch and compile times beside intel-llvm's | verified |

## Open questions

1. Does WSL2 over the RTX 3080 Ti support `libcuda.so.1` and Vulkan-to-CUDA `OPAQUE_FD` external
   memory import? A `vulkaninfo` check and one `cuImportExternalMemory` probe inside WSL2 settle
   whether WSL2 joins the large runs (BACKENDS, Open question 5); until confirmed, WSL2 does not
   gate criteria 1 or 4.
