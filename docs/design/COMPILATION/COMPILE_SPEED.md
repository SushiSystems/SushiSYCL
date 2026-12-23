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

On Windows `<limits>` includes `<intrin.h>`, whose vector intrinsics (`<immintrin.h>`, 580 ms) take
most of its time, and
`<string>`, `<vector>`, `<memory>` and `<functional>` all include `<limits>`. A second pass that
needs none of them still pays about a second to parse them, because the source includes them.

### The device pass

A spike compiled one kernel of four captures through the design's own passes, once with the core
headers and once with fourteen standard headers before them, as a consumer's source has. Processor
time of the device pass, clang 23, C++17 on Windows, medians of six runs beside another build:

| Device pass | Processor time |
| --- | --- |
| Core headers alone | 190 ms |
| With fourteen standard headers | 2,260 ms |
| The same, parsed and not compiled | 2,050 ms |
| The same at `-O0` | 2,220 ms |
| With a light `<immintrin.h>` | 1,190 ms |
| With that and delayed template parsing | 1,020 ms |
| Full headers from a precompiled header | 650 ms |
| Light headers, delayed templates and a precompiled header | 440 ms |

Nine tenths of the pass is reading headers, and `<immintrin.h>` alone is about half of it. Lowering
the optimisation level saves nothing. `ptxas` took 11 ms on this kernel. The host pass falls from
1,910 ms to 270 ms with its own precompiled header.

## Rulings

**The device pass reads a light `<intrin.h>` on Windows.** MSVC's standard headers include it for a
few scalar functions, and it brings every x86 vector intrinsic up to AVX-512, which no GPU can run.
The driver puts a header of its own first on the device pass's path. It declares the vector types,
which the C runtime's `<wchar.h>` names, and leaves the vector functions out. A source that includes
`<immintrin.h>` by name gets clang's own, so host code that calls vector intrinsics still parses.

**The device pass keeps the host's template parsing.** In C++17 clang delays the parsing of template
bodies on Windows until they are used. The device line keeps `-fdelayed-template-parsing` when the
base line has it, and does not add it when it is absent, so both passes accept the same source.

**A source without a kernel is compiled without `-fsycl`.** Of the 397 sources sushiblas compiles
with `-fsycl` in its Release tree, 66 hold no kernel, all of them tests, and each still pays one
device pass per target. `<sycl/sycl.hpp>` compiles with and without `-fsycl` to the same types and
symbols, and the driver prints one line naming a source whose device passes found no kernel, so the
consumer can move it.

**One precompiled header per pass.** A device pass refuses the host's precompiled header, since its
target and options differ. A header precompiled by the device pass itself loads, and the kernel
compiled against it has the same PTX as without it. When `sushisycl++` is
asked for a precompiled header with `-fsycl`, it therefore writes one file per pass, `X.pch` for the
host and `X.pch.<target>` for each GPU target. A source that names `X.pch` gets the file of each
pass. A missing or outdated device file is an error that names it, never a silent slow build.
CMake writes one precompiled header per target with the target's own flags, so `-fsycl` has to be a
flag of the target, and the SYCL sources then sit in a target of their own. sushicore's
`sushi_precompile_headers` leaves device sources out today through its `SKIP` list; under SushiSYCL
a consumer stops listing them there. A CMake build with such a target is untested until phase 8.

Building the light device file takes about as long as parsing its headers once, 1,080 ms of
processor time, and each source then saves 580 ms, so it pays from the second source of a target on.
The file is 9 MB per GPU target (15 MB with the full `<intrin.h>`) and 14 MB for the host.

**A header budget, held by a test.** The headers a kernel needs (`device/`, the core `direct`
modules, `api/index_space`, `api/atomics`, `api/group_algorithms`, `api/math`) include `<cstdint>`,
`<cstddef>`, `<type_traits>` and `<cmath>` and no other standard header. `<limits>`, `<string>`,
`<vector>` and `<functional>` appear only in the headers whose interface names them. The split
headers of revision 13 follow the same line, so a source that includes the areas it uses parses less
than one that includes `<sycl/sycl.hpp>`. A small test compiles each kernel-side header with `-H`
and fails when the list grows. It compares names, so a busy CI runner cannot make it flaky.

**Little host code per kernel.** `sycl_kernel_launch<K>` fills one record (slot, address, size) and
calls the runtime. Everything after that call is compiled once, in the runtime. Every kernel of a
consumer instantiates this template, so its length is multiplied by the number of kernels.

**The base line is queried for every source.** 37 ms is about a hundredth of what a SYCL source
costs to parse today, and a cache would need a rule for when it is stale.

**No device link and one image per source** stay the largest saving on a rebuild: an edit compiles
one source and links host objects (COMPILATION, Solution).

## Decided by measurement

COMPILATION phase 8 measures two more changes on sushiblas's SYCL sources, and each is kept only if
a full build or a one-file rebuild gets faster by more than the spread of the runs.

- **Reusing a cubin.** `ptxas` turns the same PTX into the same cubin, so the driver can keep the
  last ones in the build directory under the SHA-256 of the PTX, the `ptxas` version and its
  options. An edit to host code alone would then skip `ptxas`. With line tables in the PTX, an added
  line changes the key, so a Debug build gains less.
- **Running the passes at the same time.** The host pass waits for the device passes because it
  embeds their image. If the image went into a named section of the finished object instead, through
  `llvm-objcopy`, the passes could overlap and a one-file rebuild would take the longest of them.
  The device passes of several targets depend on nothing of each other and overlap in any case. A
  full build has a source per core anyway and gains little, and each compile step holds more memory
  at once, which the build gate has to be told (Open question 2).
