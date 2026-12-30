# Compile speed

A source is parsed once per pass, so what a header costs is paid by the host pass and by every
device pass. This page says where that time goes and what SushiSYCL does about it. What the device
code gains from facts known at compile time is on page CODE_GENERATION.

## Where the time goes

Measured on the owner's Windows machine with the clang 23 nightly and the installed MSVC standard
library, `-fsyntax-only` in C++17:

| Work | Time |
| --- | --- |
| Starting clang on an empty source | 40 ms |
| The `-###` query for the base line | 37 ms |
| `<type_traits>`, `<cmath>`, `<atomic>` or `<tuple>`, each alone | 85 to 110 ms |
| `<intrin.h>` | 600 ms |
| `<limits>` | 660 ms |
| `<limits>`, `<memory>`, `<string>`, `<functional>`, `<vector>` and `<tuple>` together | 1,040 ms |
| `<sycl/sycl.hpp>` of DPC++ with `-fsycl` and `nvidia_gpu_sm_86` | 3,350 ms |
| `ptxas -O3` on a kernel of one store | 28 ms |

On Windows `<limits>` brings in `<intrin.h>`, whose vector intrinsics (`<immintrin.h>`, 580 ms) take
most of its time, and
`<string>`, `<vector>`, `<memory>` and `<functional>` all include `<limits>`. A second pass that
needs none of them still pays about a second to parse them, because the source includes them.

### The device pass

A spike compiled one kernel of four captures through the design's own passes with clang 23 in C++17,
once with the core headers and once with fourteen standard headers before them, as a consumer's
source has. The times are processor time, medians of five runs or more beside other builds. The
Linux column reads the headers of Ubuntu 26.04 (libstdc++ 15) with the same compiler on the same
Windows machine and leaves out file access, so it compares headers and not systems.

| Device pass | Windows headers | Linux headers |
| --- | --- | --- |
| Core headers alone | 190 ms | 125 ms |
| With fourteen standard headers | 2,170 ms | 1,190 ms |
| With a light `<intrin.h>` and delayed template parsing | 1,020 ms | No such header |
| From a precompiled header | 330 to 440 ms | 480 ms |
| From one with its templates instantiated | 220 ms | 340 ms |

Nine tenths of the pass is reading headers. On Windows `<immintrin.h>` alone is about half of it,
and compiling at `-O0` saves nothing. `ptxas` took 11 ms on this kernel. The host pass falls from
1,910 ms to 270 ms with its precompiled header on Windows, and from 1,140 ms to under 30 ms with
Linux's headers and the templates instantiated.

Of the 220 ms that stay, a trace gives 160 ms to one step of intel/llvm's front end,
`AddToCallGraph`. A source with no kernel pays for it too, and the host pass does not. What it does
there is not looked into; the move to an upstream front end (COMPILATION, Open question 1) shows
whether it goes.

### Beside intel-llvm

The whole compile of the same kernel, processor time, the two toolchains in turn, medians of five:

| Toolchain | Device pass | `ptxas` | Host pass | Sum |
| --- | --- | --- | --- | --- |
| intel-llvm (clang 21), `<sycl/sycl.hpp>`, one GPU target, link not counted | | | | 6,330 ms |
| SushiSYCL's passes, fourteen standard headers read | 1,970 ms | 16 ms | 1,630 ms | 3,610 ms |
| SushiSYCL's passes with the rulings below | 280 ms | 16 ms | 60 ms | 360 ms |

The spike had no SYCL header, so the standard headers stand in for it. The time to build the
precompiled headers is not in the last row. No wall clock time is given: the machine was never free
long enough to take one that other work did not touch.

### Beside DPC++, with the finished driver

Elapsed time on the owner's machine (Ryzen 7600X, Windows), C++17, one target `nvidia_gpu_sm_86`,
medians of five runs with their extremes. DPC++ is intel-llvm's clang 21, SushiSYCL reads kernels
with the clang 23 nightly.

| What is compiled | DPC++ | SushiSYCL | SushiSYCL, header precompiled |
| --- | --- | --- | --- |
| SushiRuntime's `runtime_probe_kernels.cpp` to an object, `-O3` | 7.50 s (6.27–8.96) | 6.17 s (5.51–6.81) | 1.55 s (1.54–1.58) |
| A program of three kernels to an object, `-O2` | 4.63 s | 4.65 s | 1.46 s |
| The same with its link | 5.12 s (5.08–5.31) | 4.68 s (4.66–4.71) | 1.49 s (1.49–1.50) |

DPC++ leaves the GPU's code to the link, and `sushisycl++` finishes it in the object. Without a
precompiled header the two take about the same: 4.22 s of the 4.65 s are the two passes over
`<sycl/sycl.hpp>`. So the gain is the precompiled header, whose two files take 4.1 to 4.6 s once
and 37 MB. DPC++'s driver wrote none for a GPU target: its bundler refused the file type `pch`.

### SushiRuntime's Debug build

One file of SushiRuntime's Release build compiled by each toolchain is in
[BENCHMARKS](../../reference/BENCHMARKS.md), which `sy bench compile_time` measures. DPC++ compiles
for `spir64` and `nvidia_gpu_sm_86`, SushiSYCL for `nvidia_gpu_sm_86` and `host`, so both make code
for the CPU and the GPU. The other numbers here are of the Debug trees of both, on the same machine
on 2026-12-25.

The links differ more. In the last full build of the DPC++ tree 25 links of device code took 132 s,
the longest 33 s for a test program and 25 s for `sushiruntime.dll`. SushiSYCL's 28 links took 14 s,
the longest 2 s. So a one-file edit in the library costs DPC++ that device link too.

`test_graph.cpp` costs 14.6 s for `host` alone and 25.5 s for `nvidia_gpu_sm_86` alone, which holds
a host pass too, and the elapsed time was 1 s above that. The host pass and the GPU's are
about equal, and in this measurement they ran one after the other.

### SushiSYCL's own kernel tests, built by CMake

The 57 objects of the tests with kernels, all rebuilt by `sy build` at 12 jobs in a Debug tree on
the owner's machine. With the donors of `sushisycl_precompile_kernel_tests` the precompiled header
holds `<gtest/gtest.h>` and the common standard headers, and its own time is in the numbers. Each
row has every run that was taken.

| Targets | Elapsed, without | Elapsed, with | Sum of the jobs, without | With |
| --- | --- | --- | --- | --- |
| The host | 38.4 s, 35.7 s | 22.0 s, 25.4 s | 385 s, 353 s | 180 s, 196 s |
| The host, `nvidia_gpu_sm_86`, `amd_gpu_gfx1036` and `spir64` | 124.0 s | 74.7 s, 65.3 s | 1,301 s | 660 s, 601 s |

One header for the three GPU targets and the host takes 12.1 s in C++17 and 21.5 s in C++26 while
the machine is busy, and 74 MB and 103 MB.

### SushiSYCL's own header

The host pass over `<sycl/sycl.hpp>` as phase 2 of API left it, with devices, queues, events and
USM, without a precompiled header. Processor time, medians of five on the same machine:

| Source | C++17 | C++26 |
| --- | --- | --- |
| The header alone, `-fsyntax-only` | 2,470 ms | 3,200 ms |
| The header and one kernel, `-O2`, to an object | 3,380 ms | 4,140 ms |

Three traces each split the reading. The vector intrinsics of `<immintrin.h>`, which `<limits>`
brings in, take 1.6 to 1.7 s in both modes; the rest of the standard headers 1.1 to 1.4 s in C++17
and 2.0 to 2.1 s in C++26; SushiSYCL's own headers 0.3 to 0.4 s and 0.8 to 1.0 s.

With groups, atomics, reductions, host tasks and buffers added, the header alone takes 1,625 ms in
C++17 and 2,344 ms in C++26 in a new session (processor time, medians of five). A source with the
standard headers it reads and nothing else takes 1,359 ms and 1,750 ms there, so SushiSYCL's 175
headers cost 0.27 s and 0.59 s.

The vector types, the math functions and `is_device_copyable` add little to that. In one session
(processor time, medians of five) the header takes 1,891 ms in C++17 and 2,594 ms in C++26, and the
same header without them 1,859 ms and 2,516 ms. `math_functions.hpp` alone takes 234 ms and 281 ms,
of which its four standard headers are 172 ms and 203 ms. A math function of one number is a
template for this: a program compiles the ones it calls and only parses the others.

The headers of a kernel with work-groups stay inside the budget below. Alone, in C++17 on Windows
(elapsed time, medians of 15), `item.hpp` takes 122 ms, `nd_item.hpp` with every group algorithm
156 ms, and the two with `api/memory_spaces` 1,275 ms, because a `local_accessor` has reverse
iterators and MSVC's `<iterator>` reads `<limits>`. A program that includes `<sycl/sycl.hpp>` reads
`<limits>` once either way.

### sushiblas, the largest consumer

One file at a time in sushiblas's Debug tree on the owner's machine, for `nvidia_gpu_sm_86` and
`host`, elapsed time of one run each, with the clang 23 nightly and one pass after the other. Its
matrix products hold 66 kernels and more in one source.

| Source | Elapsed | Memory | Object |
| --- | --- | --- | --- |
| `run_product_f32.cpp` | 89.7 s, 95.8 s | 1.4 GB | 76.1 MB |
| `run_product_f16.cpp` | 47.4 s | 0.4 GB | 27.1 MB |
| `run_product_c128.cpp` | 27.4 s | 0.3 GB | 19.8 MB |
| `gemv.cpp` | 10.9 s | 0.2 GB | 5.3 MB |

In `run_product_f32.cpp` the device pass takes 46 s, `ptxas` 20 s and the host pass 24 s. With
`#embed` and line tables its host pass took 8.4 GB, and its object was 180 MB.

A header precompiled for every pass, with the common standard headers, `<sycl/sycl.hpp>` and the
interface of SushiRuntime, takes 6 s and 62 MB once. `gemv.cpp` then takes 6.6 to 6.8 s where it took
10.7 to 11.1 s, and `run_product_c128.cpp` 21.4 s where it took 27.4 s.

### The whole Debug trees of sushiblas and sushiai

Full Debug builds on the owner's machine on 2026-12-26, six jobs at a time, one build each. The
times are ninja's: each compile or link from its start to its end, added up over the objects both
trees of a repository hold. DPC++ compiles for `spir64` and `nvidia_gpu_sm_86`, SushiSYCL with the
release 7.2.1 for `nvidia_gpu_sm_86` and `host`.

| What is added up | DPC++ | SushiSYCL |
| --- | --- | --- |
| sushiblas, 1,028 objects | 14,478 s | 4,255 s |
| sushiblas, 18 links | 2,221 s | 21 s |
| sushiai, 1,384 objects | 9,267 s | 5,931 s |
| sushiai, the links, 17 and 22 | 488 s | 55 s |

These ratios are not the compiler's alone. The DPC++ trees are of 15 and 20 December and were built
beside other work, and sushiblas's had no precompiled header, while SushiSYCL's tree reads one in 894
of the 1,028 objects. Sources without kernels could read one with DPC++ too, and 170 of them were
compiled with `-fsycl` in the DPC++ tree alone. The rows by kind tell more:

| Objects | Count | DPC++ | SushiSYCL |
| --- | --- | --- | --- |
| sushiblas, with kernels; only SushiSYCL has a precompiled header | 286 | 6,666 s | 2,030 s |
| sushiblas, without kernels, no precompiled header on either side | 123 | 581 s | 460 s |
| sushiai, with kernels, no precompiled header on either side | 13 | 726 s | 83 s |
| sushiai, without kernels, no precompiled header on either side | 940 | 6,939 s | 4,106 s |
| sushiai, without kernels, a precompiled header on both sides | 429 | 1,552 s | 1,719 s |

`fused_kernels.cpp` is 156 s of the third row's 726 s and holds fewer kernels in SushiSYCL's tree.
Were sushiblas's sources without kernels as fast under DPC++ as they are under SushiSYCL, its objects
would take about 8,900 s against 4,255 s, and with the links about 11,100 s against 4,280 s. A
SushiSYCL compile also runs two passes at once, so elapsed time flatters it when cores are idle.

SushiSYCL's build of sushiblas took 875 s from start to end. Its longest object, `run_product_f32.cpp`,
took 114 s and 1,951 MB, both halves of the driver counted. Six sources over 10 s are more than a tenth
slower than with DPC++, which leaves their machine code to the link: `trsm.cpp` 65 s against 35 s,
`tpsv.cpp` 45 against 25, `tbsv.cpp` 43 against 26, `trsv.cpp` 38 against 25, `syrk.cpp` 39 against 33
and `syr2k.cpp` 41 against 36.

### Which build of clang reads the kernels

clang's own build decides more than any option of the line. The nightly packages of intel/llvm carry
LLVM's assertions, checks clang runs on itself, and its releases do not. LLVM's releases for Windows
and Intel's oneAPI are also built with rpmalloc, a faster allocator. Processor time on the owner's
machine, Debug, without a precompiled header, beside other builds:

| Compiler | `gemv.cpp` (25 kernels) | `trsm.cpp` (148 kernels) | The device pass of `trsm.cpp` |
| --- | --- | --- | --- |
| intel/llvm nightly of 2026-07-26, with assertions | 15.7 s (15.7–17.2) | 80.6 s | 50.2 s |
| intel/llvm release 7.2.1 | 10.0 s (9.7–10.8) | 56.6 s | 33.4 s |
| oneAPI 2026.2.1 | 6.1 s (5.9–7.2) | 42.3 s | 23.7 s |
| LLVM 23.1.7 | Not finished | Not finished | 22.0 s |

The first column is a median of three runs, the others are one run each. The first two write PTX of
the same size. LLVM 23.1.7 compiles the device pass, and `ptxas` then refuses the PTX of `gemv.cpp`:
40 functions that only initialise the standard library's streams stand in it, 3.4 MB of text, and
they call an `operator delete` nobody defines. It also warns about every `__declspec(dllexport)` the
pass reads.

## Rulings

**A released clang reads the kernels.** The configure warns when the front end it took carries
assertions, which `clang++ --version` tells. Which release that is stays with the seam `FrontEnd`:
intel/llvm's today, LLVM's own once the three points of Open question 1 of COMPILATION are settled.

**The NVIDIA pass packs no scalars into vectors.** clang's SLP vectoriser joins neighbouring scalar
operations, and up to `sm_90` an NVIDIA GPU has packed arithmetic for 16-bit numbers alone. Without
`-vectorize-slp` the PTX of `gemv.cpp`, `trsm.cpp` and `run_product_c128.cpp` is the same to the
byte. In `run_product_f16.cpp` 14 of 97 kernels lose 630 instructions that only packed and unpacked
pairs, and no kernel had gained a packed operation. The device pass takes 30.8 s where it took
33.4 s on `trsm.cpp`, and 18.5 s where it took 21.3 s on `run_product_f16.cpp`.

**The host pass runs beside the device passes.** It needs nothing of theirs but the image, so the
object reserves a section and the driver fills it when both halves are done. An edit of one source
then costs the longer half: `gemv.cpp` without a precompiled header takes 5.6 s (5.3–5.7) where it
took 10.6 s (10.0–11.7), medians of five runs taken in turn with the clang 23 nightly. The host pass
writes its messages to a file and the driver prints them after those of the device
pass, so they never mix. The build gate of sushicore measures a compile step with every program it
starts, on Windows the memory all of them hold at once, so it needs no word of the overlap.

**The compiler never reads the image.** `#embed` costs the front end about 55 bytes of memory for
each byte of the image: 20 MB took 0.7 s and 1.1 GB. `fill_section()` appends the bytes to the
finished object instead. A line that also links has no object to finish; its integration header
places the image with `.incbin`, which takes 0.08 s and 57 MB for the same bytes. The image keeps
`#embed` where the driver ends before the code is assembled, since the file would be gone: `-S`,
`-emit-llvm` and bitcode for a link-time optimisation.

**The device pass reads no vector intrinsics on Windows that the source did not ask for.** The C
runtime's `<wchar.h>` includes `<intrin.h>`, which brings every x86 vector intrinsic up to AVX-512.
No GPU can run one. The driver puts a `<wchar.h>` of its own first among the system headers of a
device pass (`applications/sushisycl_cxx/device_headers/`). It includes clang's `<emmintrin.h>`, as
the text functions of the runtime use SSE2, hides `<intrin.h>` while Microsoft's `<wchar.h>` is
read, and shows it again. A source that includes `<intrin.h>` or `<immintrin.h>` by name gets
clang's own, so host code that calls vector intrinsics still parses.

The header hides `<intrin.h>` behind the guard clang gives it. Under a clang with another guard the
pass reads the whole header again and stays right. The same happens when the host line allows more
than the SSE2 of x86-64, such as with `-mavx2`, because the runtime then uses those functions too.

| Device pass for `sm_86` over `<sycl/sycl.hpp>`, parsing alone | C++17 | C++26 |
| --- | --- | --- |
| With every vector intrinsic | 2,984 ms (2,562–3,594) | 4,344 ms (4,094–4,750) |
| With the `<wchar.h>` of the driver | 2,234 ms (1,594–2,328) | 3,125 ms (2,500–3,281) |

Processor time, medians of seven runs taken in turn on a busy machine, without a precompiled header.

**The device pass keeps the host's template parsing.** In C++17 clang delays the parsing of template
bodies on Windows until they are used. The device line keeps `-fdelayed-template-parsing` when the
base line has it, and does not add it when it is absent, so both passes accept the same source.

**A source without a kernel is compiled without `-fsycl`,** since it would pay one device pass per
target for nothing. `<sycl/sycl.hpp>` compiles with and without `-fsycl` to the same types and
symbols, and the driver prints one line naming a source whose device passes found no kernel, so the
consumer can move it. sushiblas compiles 70 tests for the host alone for this reason.

**One precompiled header per pass.** A device pass refuses the host's precompiled header, since its
target and options differ. A header precompiled by the device pass itself loads, and the kernel
compiled against it has the same PTX as without it. When `sushisycl++` is
asked for a precompiled header with `-fsycl`, it therefore writes one file per pass, `X.pch` for the
host and `X.pch.<target>` for each GPU target. A source that names `X.pch` gets the file of each
pass. A missing or outdated device file is an error that names it, never a silent slow build.
CMake writes one precompiled header per target with the target's own flags, so `-fsycl` has to be a
flag of the target, and the SYCL sources then sit in a target of their own. sushicore's
`sushi_precompile_headers` leaves device sources out today through its `SKIP` list; under SushiSYCL
a consumer stops listing them there. `tests/package/` builds such a target against the installed
package, and SushiSYCL's own kernel tests are built this way for every GPU target.

Sources chosen with `add_sycl_to_target(... SOURCES ...)` cannot read the header of their target,
which is written without SYCL and maybe by another clang. `PRECOMPILED_FROM <donor>` gives them the
one of `<donor>`, a target compiled with SYCL as a whole, so a target that mixes both kinds of source
has a header for each. `<donor>` compiles for the same devices, which the configure checks, and with
the same definitions, which clang checks.

The driver builds and reads every one of these files with `-fpch-instantiate-templates`, so the
templates a header uses are instantiated once, in the file, and not again in every source. On
Windows that took a third off the device pass and left the kernel's PTX unchanged.

Building the light device file takes about as long as parsing its headers once, 1,080 ms of
processor time, and each source then saves 800 ms, so it pays from the second source of a target on.
The file is 9 MB per GPU target (15 MB with the full `<intrin.h>`) and 14 MB for the host.

**A header budget, held by a test.** The headers a kernel needs (`device/`, the `direct` modules,
`api/index_space`, `api/atomics`, `api/group_algorithms`, `api/item_shapes`, `api/math` and
`api/vector_types`) include `<cstdint>`, `<cstddef>`, `<type_traits>` and `<cmath>` and no other
standard header. `<limits>`, `<string>`, `<vector>` and `<functional>` appear only in the headers
whose interface names them, so the limits of `half` have a header of their own. With the split
headers of revision 13 (API phase 8) a source that includes the areas it uses would parse less than
one that includes `<sycl/sycl.hpp>`. `tools/tests/test_header_budget.py` follows the includes of
each kernel-side header and fails when the list grows. It reads names and starts no compiler, so a
busy CI runner cannot make it flaky.

**Little host code per kernel.** `sycl_kernel_launch<K>` fills one record (slot, address, size) and
calls the runtime. Everything after that call is compiled once, in the runtime. Every kernel of a
consumer instantiates this template, so its length is multiplied by the number of kernels.

**The base line is queried for every source.** 37 ms is about a hundredth of what a SYCL source
costs to parse today, and a cache would need a rule for when it is stale.

**No device link and one image per source** stay the largest saving on a rebuild: an edit compiles
one source and links host objects (COMPILATION, Solution).

## Decided by measurement

COMPILATION phase 8 measured three changes. A change is kept only if a full build or a one-file
rebuild gets faster by more than the spread of the runs. The driver of v0.0.3 and v0.0.4, Release,
`nvidia_gpu_sm_86`, wall time of one source at a time on the owner's idle Windows machine on
2026-12-30 and 31. The first two columns are medians of five runs, the third of two:

| Step | `gemv.cpp` | `runtime_probe_kernels.cpp` | `run_product_f16.cpp` |
| --- | --- | --- | --- |
| One GPU, precompiled header | 3.57 s | 2.18 s | 35.2 s |
| Its host pass alone | Not measured | 2.11 s | 35.9 s |
| `ptxas` alone | 0.36 s | 0.03 s | 7.0 s |
| One GPU, no precompiled header | 5.03 s | 2.08 s | Not measured |
| The same with the light `<wchar.h>` in the host pass | 4.66 s | 1.53 s | Not measured |
| Two GPUs, one device pass after the other | 6.45 s | 2.64 s | 43.0 s |
| Two GPUs, as two whole steps at once | 5.14 s | 2.35 s | 47.8 s |

**The host pass keeps the C runtime's `<wchar.h>`.** The light one saves 0.4 to 0.6 s on a source
without a precompiled header and nothing on one with it, and the large consumers compile their
kernels with one. Host code that calls a vector function and includes no header for it compiles
today and would stop compiling.

**The driver keeps no cubins.** A cubin found by the SHA-256 of its PTX would save `ptxas` on an edit
of host code. `ptxas` runs in the device half, and the step waits for the longer half. Where `ptxas`
takes longest, in `run_product_f16.cpp`, the host pass alone takes as long as the whole step.

**The device passes of several GPUs still run one after another, and phase 16 changes it.** Two whole
steps at once are the worst case of it, since they run the host pass twice. They were faster on
`gemv.cpp` and slower on `run_product_f16.cpp`, whose host pass alone takes 35.9 s of the 43.0 s.
On `gemv.cpp` they held 549 to 685 MB at once against 355 to 373 MB in turn. A build for the GPU of
the machine has one device pass and gains nothing, so v0.1.0 does not wait for it.
