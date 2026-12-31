# Code generation

Each device pass builds its `-cc1` line from the host compile's line (COMPILATION, Design). That
line also carries the host's code generation settings: the optimisation level, the contraction mode,
the CPU and its features, the debug format. Copied as they are, they set the speed of the device
code, and a consumer's Debug build would run unoptimised kernels. This page reviews what nvcc, clang
and DPC++ do with these settings and records the ones every SushiSYCL device pass uses.

## Literature review

- **nvcc.** Its `-O` option sets the "optimization level for host code". Device code is optimised
  unless `-G` asks for device debug information, which "turns off all optimizations on device code"
  unless `--dopt` is also given; `-lineinfo` adds line numbers to optimised device code. By default
  `--fmad` is `true` and contracts multiplies and adds "into floating-point multiply-add operations
  (FMAD, FFMA, or DFMA)", `--ftz` is `false` and keeps denormals, and `--prec-div` and
  `--prec-sqrt` are `true` and round as IEEE asks. Relocatable device code is off by default, and
  the manual warns that "separately compiled code may not have as high of performance as whole
  program code" because it cannot inline across files
  ([nvcc manual](https://docs.nvidia.com/cuda/cuda-compiler-driver-nvcc/index.html)).
- **Clang.** `-ffp-contract` defaults to `on` for C and C++, which fuses a multiply and an add
  within one expression, to `fast` for CUDA, which fuses across statements, and to
  `fast-honor-pragmas` for HIP ([user's manual](https://clang.llvm.org/docs/UsersManual.html)).
- **DPC++.** The `-###` lines of the clang 23 nightly that sushicore provisions show its NVPTX
  device pass taking the host's optimisation level, `-O0` in a Debug compile, and the host's
  `-ffp-contract=on`. It sets its own CPU, PTX version, relocation model and frame-pointer mode,
  and leaves out the host's `-fms-volatile`. Above `-O0` it forces the kernel lambda inline: the
  driver passes `-fno-sycl-force-inline-kernel-lambda` at `-O0` only. It links device code across
  the program (`-fgpu-rdc`). For NVIDIA alone it passes `-enable-memcpyopt-without-libcalls`, which
  turns on LLVM's pass over memory copies; the pass is off where no `memcpy` can be called, which is
  every GPU of NVIDIA and AMD.
- **LLVM's NVPTX back end** lowers a `byval` kernel parameter in one of three ways
  ([NVPTXLowerArgs.cpp](https://github.com/llvm/llvm-project/blob/main/llvm/lib/Target/NVPTX/NVPTXLowerArgs.cpp)).
  When it can trace every use as a read, the uses load straight from parameter space. A grid
  constant on `sm_70` with PTX 7.7 or later gets a generic pointer into parameter space. Any other
  parameter is copied into local memory first. A kernel object whose call operator is not inlined
  hands its address to that call as `this`, so it takes the third way: each thread copies the whole
  object into local memory before the kernel starts.

## The choice

SushiSYCL takes nvcc's settings for optimisation, contraction, floating-point precision and line
numbers, and replaces the host's code generation flags as DPC++ does. `compiler/driver` derives
one device base line under the rulings below, and each `DeviceTarget` adds its triple, CPU,
features and libraries to it, so the rulings hold for the NVPTX target and for the AMD and SPIR-V
targets that follow it. One device image per translation unit (COMPILATION, Solution) is nvcc's
default whole-program mode: a kernel and every function it calls from its source are optimised
together.

**Ruling: the device base line keeps the host's language flags and sets its own code generation
flags.** It keeps the language standard, the macros, the include paths, the warnings, the
floating-point flags the user wrote, such as `-ffast-math`, and the MSVC compatibility flags, so
both passes parse the source alike. It replaces the optimisation level, the contraction mode, the
debug options, the CPU, every `-target-feature` and the relocation model. It drops `-fms-volatile`,
which gives volatile accesses acquire and release ordering in host code built for MSVC. A device
pass cannot read the host's precompiled header, so `-include-pch` names the device pass's own file
instead (page COMPILE_SPEED).

**Ruling: every device pass compiles at `-O3`, whatever the host's level, and `ptxas` runs with
`-O3`.** For AMD the level belongs to AMD's compiler, which runs after the front end's pass (page
AMD_TOOLS). nvcc does the same. A consumer's Debug build then runs the kernels its Release build
runs, so its Debug tests exercise the code that ships. SushiSYCL offers no unoptimised device build
for a device debugger.

The ruling does not reach the host device. Its kernels are compiled in the host pass with the code
around them, and clang gives a source one level, so a Debug build runs them at `-O0`. In sushiblas's
CI on Windows on 2026-12-30 all medium tests passed in Debug, but
`Medium_FrameworkSimTest.DeepForwardPass` took 26.6 s against its limit of 5 s. A consumer that tests
on the processor within time limits builds Release, as sushiblas's job does.

**Ruling: a device pass writes line tables only when `-fsycl-device-line-tables` asks for them.** The
host's `-g` does not ask, as in nvcc, where `-lineinfo` is an option of its own. A Debug build needs
them for no stack trace, and they cost it much: on sushiblas's `run_product_c128.cpp` the PTX is
24.6 MB with them and 7.0 MB without, the cubin 12.6 MB and 4.0 MB, and `ptxas` takes 18.4 s and
16.1 s. With the option the pass emits line tables only (`-debug-info-kind=line-tables-only`, in
DWARF; the host's CodeView never reaches the device). NVIDIA's pass emits line directives alone,
since `ptxas` optimises no code with other debug information, names each file in one string
(`-fno-dwarf-directory-asm`), the only form `ptxas` reads, and `ptxas` gets `-lineinfo`. A profiler
then maps each instruction to its source line, and the code stays optimised.

**Ruling: the device fuses multiplies and adds across statements (`-ffp-contract=fast`) unless the
user's line names `-ffp-contract`.** This is nvcc's default and clang's default for CUDA. A fused
multiply-add rounds once where the separate pair rounds twice. The driver reads the user's choice
from the user's own line, because clang's driver writes `-ffp-contract=on` into every base line.
DPC++ compiles with `on`, so a SushiSYCL kernel can differ from its intel-llvm build in the last
bits of a fused expression; the consumers' large tests on the RTX 3080 Ti (FIRST_RELEASE, criterion
4) show whether any test depends on the unfused rounding.

**Ruling: a signed integer that overflows is undefined on a device, unless the user's line names
`-fwrapv` or `-fno-strict-overflow`.** The clang 23 that sushicore provisions writes `-fwrapv` into
every base line for MSVC, whose own compiler wraps such integers. The clang 21 of DPC++ does not, nor
does either on Linux. In a device pass the flag takes the promise that it does not overflow from
every sum of two `int`s. LLVM then widens the sum after the addition, so a load computes its whole
address where a constant offset would do, and it unrolls fewer loops and by less. The device half of
a source would also differ between the two systems. Leaving the flag out is not enough:
`-fms-compatibility`, which the pass needs to parse Microsoft's headers, has the same effect. So the
driver writes `-fno-wrapv` into the pass where the host's job wraps and the user's own line does not
ask for it. Host code keeps clang's flag.

These rows of sushiblas, whose kernels are the same in both columns, moved with the promise and the
other changes of v0.1.0 together; no run timed the promise alone. The columns are SushiSYCL's median
time over DPC++'s in three rounds on an idle RTX 3080 Ti (2026-12-31).

| Row | v0.0.4 | v0.1.0 |
| --- | --- | --- |
| `gemm` strided 64 x 288, `HALF`, ColumnMajor | 1.083 | 1.010 |
| `gemm` strided 64 x 576, `HALF`, ColumnMajor | 1.054 | 0.968 |
| `gemm` deep 64 x 288, `HALF`, RowMajor | 1.111 | 0.992 |
| `spmm` FLOAT32 131072 | 1.084 | 0.886 |

**Ruling: denormals, division and square root keep clang's defaults.** The pass adds no flag for
them. A medium test compiles a `float` division and finds `div.rn.f32` and no `.ftz`, which matches
nvcc's defaults (`test_nvptx_compiler/test_generated_code.cpp`). A user's `-ffast-math` still
reaches the device through the base line.

**Ruling: a device pass keeps the calls of the C library's math functions (`-fmath-errno`).** Without
the flag clang turns `std::sin` into LLVM's `llvm.sin`, for which the NVPTX back end has no code:
of 116 pairs of a `<cmath>` function and a type, 77 did not compile. With it clang assumes that the
function may set `errno`, so `sin` and `__builtin_sin`, the form GCC's library uses, both stay calls,
and `device/device_math` defines them (DEVICE_LIBRARY). `floor`, `fabs` and the others that set no
`errno` stay instructions. `sqrt` and `fma` become calls too, and their definitions one instruction
again, because the targets write them as `__builtin_elementwise_sqrt` and `_fma`.
`-fno-math-builtin` was set aside: it leaves `__builtin_sin` an intrinsic, so kernels would compile
with Microsoft's library and fail with GCC's. `lround` alone needs more, since clang refuses that
built-in in every SYCL device pass: `-fno-builtin-lround` makes it an ordinary function, and the
driver's `<cmath>` turns the built-in GCC's library names into it.

**Ruling: the kernel body is inlined into its entry point at every level.** Every shape of a launch
calls the kernel object through `call_kernel()` (`direct/commands`), in a statement marked
`[[clang::always_inline]]`, which the clang 23 nightly accepts in both passes, and each function
between the entry point and that call is marked `[[gnu::always_inline]]`. One function left without
the mark is enough to lose this for a large kernel: the optimiser kept 56 of the 66 kernels of
`run_product_c128.cpp` behind a call. With the whole way marked its device pass takes 12.8 s where it
took 28.3 s, and `ptxas` 5.6 s where it took 16.1 s. The object's fields are then read from parameter
space where they arrive, as DPC++ arranges with `-fsycl-force-inline-kernel-lambda`.

**Ruling: a value of a kernel stays in registers wherever LLVM can keep it there.** Private memory
of a GPU is memory, and an access of it costs one. LLVM's defaults left it in 30 of the 100 kernels
of sushiblas's `trsv.cpp` and in 35 of the 148 of `trsm.cpp`, for two reasons, and the device passes
set two options against them.

- *A struct that is copied before its fields are read.* LLVM's pass over memory copies is off for a
  GPU. An address chosen at run time, as in `by_row ? square.column : square.row`, can then point
  into the copy, and the struct stays in memory. `-enable-memcpyopt-without-libcalls` turns the pass
  on for NVIDIA, and for AMD in the front end's pass. For SPIR-V it changes nothing.
- *A member function too long to inline.* The call takes the address of the kernel object, so each
  work-item first copies all captures into private memory, 216 bytes in `trsm.cpp`. DPC++ does the
  same. `-inline-threshold=1000` raises LLVM's limit of 250, and LLVM multiplies either by 11 for
  NVIDIA. At 400 half of the copies stay; from 500 to 20,000 the PTX of both files is the same.
  SPIR-V has no such factor, so its pass gets 11,000. AMD's compiler inlines these functions itself.
  A function marked `noinline`, or one that calls itself, still costs the copy.

With both, no kernel of `trsv.cpp` holds private memory. Five of `trsm.cpp` do, as with DPC++: they
fill and read an array of more than eight elements in a loop. The PTX keeps its size, 7.3 MB and
11.8 MB, and the pass its time. For `amd_gpu_gfx1036` two of four `trsv` kernels are rid of private
memory, and the other two keep registers there that AMD's compiler had no room for. No Intel GPU has
run the new SPIR-V. Medium tests compile both cases for NVIDIA and the second one for SPIR-V.

**Ruling: for NVIDIA, LLVM leaves the blocks of a kernel in their order.** LLVM's block placement
often ends a loop so: leave when done, else fall into the first block, which stands below. In the
solve of sushiblas's `trsm` in one block `ptxas` did not unroll such a loop, and each load waited
for the last one. With that one line of the PTX turned into a branch to the start, and nothing else,
it took eight steps a turn where it took two. `-disable-block-placement` turns the pass off, and two
loads are then under way on average. In six sources of sushiblas the PTX holds as many divisions,
`double` operations and selects as before and 4 % fewer branches, and the pass takes the same time.

Three benchmark programs of sushiblas ran with and without the option on an idle RTX 3080 Ti,
2026-12-27: `triangular` in three rounds, `sparse` in six and `gemm` in nine. The ratios are
SushiSYCL's median time over DPC++'s from the same rounds; below 1 SushiSYCL is faster.

| Program or row | Without | With | Ratio without | Ratio with |
| --- | --- | --- | --- | --- |
| `triangular`, geometric mean of 176 rows | | | 0.985 | 0.975 |
| `gemm`, geometric mean of 83 rows | | | 0.969 | 0.971 |
| `sparse`, geometric mean of 57 rows | | | 0.913 | 0.927 |
| `trsm` in one block, FLOAT64 4096 | 5.64 s | 3.14 s | 2.18 | 1.25 |
| `trsm` in one block, FLOAT32 4096 | 3.15 s | 1.78 s | 0.65 | 0.38 |
| `trsm` in one block, FLOAT64 512 | 27.2 ms | 14.9 ms | 2.20 | 1.24 |
| `trsm` in one block, 8 right sides, FLOAT64 4096 | 0.94 s | 1.00 s | 0.90 | 0.99 |
| `sptrsv` FLOAT64 16384 | 5.63 ms | 6.02 ms | 0.99 | 1.10 |
| `syr2k` FLOAT32 64 | 0.026 ms | 0.029 ms | 0.93 | 1.04 |

Of the rows of `triangular` from 0.15 ms up, 43 took at least 5 % longer than DPC++'s without the
option and 16 with it. The last three rows of the table are slower with it. The `trsm` of 8 right
sides was slower in every round. The fastest rounds of `sptrsv` and `syr2k` were not, and DPC++'s
program, which was the same in all rounds, moved by as much in two rows. The option changes the code
of both kernels, so a cost there is not ruled out.

A higher limit for turning short branches into selects (`-two-entry-phi-node-folding-threshold=16`)
also unrolls that loop, and is refused. It runs both arms of more branches, so a rare arm of
`double` operations costs its time at each step. On the RTX 3080 Ti `trsm` of 512 `double` rows in
one block went from 26.2 ms to 13.5 ms, but `sum` over 2^24 `double` elements from 0.96 to 1.65 of
DPC++'s time and `var` from 0.97 to 1.57.

**Ruling: for NVIDIA, a second run of clang optimises the code again and writes the PTX.** LLVM
unrolls a loop whose length a kernel reads at run time by eight, and leaves it two counters: the
index, and the turns, which it compares with a register. The passes that would merge them have
already run by then. `ptxas` unrolls that loop once more and peels its first turn off. DPC++ runs
LLVM's optimiser twice, once from source to LLVM code and once from there to PTX, and the second
time finds one counter that falls to zero. The NVIDIA target does the same, with `-O1` in the second
run. In `gemv.cpp`, `trsm.cpp` and `run_product_f16.cpp` the machine code keeps its number of loads
and fused multiplies and changes its registers by less than 1 %. With `-O3` in the second run those
loops take the same time, and that run takes 11.2 s on `trsm.cpp` in place of 8.6 s.

**Ruling: the driver writes the last branch of a loop as `ptxas` unrolls it.** clang 23 ends many
loops with "are they equal, and unless they are, back", as `setp.eq.b64` and `@!%p bra`. `ptxas` 12.6
does not unroll such a loop. With `setp.ne.b64` and `@%p bra` it does, and it does best with a
counter compared with zero as a signed number, `setp.ne.s64`. The driver turns the first form round
when nothing else reads the predicate, and makes the comparison signed in any loop that goes back
while a number differs from zero (`ptx_loop_ends.cpp`). A comparison with a register stays unsigned:
made signed, it doubled the time of the join in the table below.

One work-item over 4,096 values, µs per launch on an idle RTX 3080 Ti (2026-12-30, driver 621.47,
median of 15 samples of 200 launches). The last row is the kernel of sushiruntime's
`graph_runtimes` that joins the branches of a step, over 30,000 values; DPC++'s takes 242 µs.

| Loop | One run | One run, new ends | Two runs | Two runs, new ends |
| --- | --- | --- | --- | --- |
| Sum of `int` into 64 bits | 79.7 | 40.4 | 80.7 | 34.4 |
| Sum of `signed char` | 44.8 | 44.8 | 41.0 | 31.2 |
| Sum of every third `float` | 78.6 | 42.5 | 78.6 | 42.3 |
| Scalar product of two `float` arrays | 80.5 | 47.0 | 80.8 | 46.4 |
| `y[i] = 2 * x[i]` | 151.0 | 148.6 | 150.2 | 148.6 |
| The join, 30,000 values | 286.6 | 281.3 | 275.5 | 237.6 |

Three more loops of one work-item and four kernels of 16 to 256 groups (rows of a dense and of a
sparse matrix, a product of matrices, a series) changed by at most 2 % in any column.

Five benchmark programs of sushiblas ran on the same day before and after both changes: `gemm` in
nine rounds, `sparse` in six, `triangular`, `level1` and `reductions_all` in three. The geometric
means of the new times over the old ones are 0.990, 0.998, 1.001, 1.003 and 1.002. Their kernels
run in full groups, and most of their loops have a length the compiler knows. One row moved by more
than 6 %: `trsm` of 512 `double` rows in one block, from 13.1 to 14.4 ms. It is not the code. The
object the old driver makes, linked into the same library an hour later, took 13.3 to 13.8 ms and
the new one's 13.4 to 13.7. The card meets its power limit in that row and lowers its clock from
1,920 to 1,680 MHz.

The second run costs no wall time where the host pass is the longer half: `trsm.cpp` takes 35.4 s and
`trsv.cpp` 23.1 s with either driver. The device half of `trsm.cpp` alone grows from 26.5 to 29.6 s.

**Ruling: for NVIDIA, LLVM rewrites the addresses of a loop only where that costs less.** LLVM's loop
strength reduction gives a loop new counters and addresses, and keeps them even when it counts more
registers and instructions for them than before. In a solve step of sushiblas's `trsm` each of eight
loads got a base address of its own and all shared one offset. By a count over the machine code of
`ptxas`, the loads then wait about ten times in 16 steps, and about five times in DPC++'s.
`-lsr-drop-solution` drops such a rewrite, and the loads step along each array from one address. A
medium test compiles a loop over two arrays and counts the additions that advance an address or a
counter: nine without the option, one with it.

Seven benchmark programs of sushiblas ran without and with it in three rounds each on an idle
RTX 3080 Ti, 2026-12-31. The ratios are SushiSYCL's median time over DPC++'s from the same rounds.
DPC++ ran sushiblas v0.7.1 and SushiSYCL newer kernels for `top_k`, `lu_factor` and `trsm`, so for
`triangular`, `linalg` and `reductions_all` only the difference between the two columns counts.

| Program or row | Without | With |
| --- | --- | --- |
| `triangular`, geometric mean of 176 rows | 0.964 | 0.956 |
| `triangular`, rows over 1.05 | 29 | 14 |
| `band_packed`, 204 rows | 0.911 | 0.892 |
| `linalg`, 24 rows | 0.887 | 0.880 |
| `reductions_all`, 120 rows | 0.824 | 0.828 |
| `sparse`, 60 rows | 0.897 | 0.901 |
| `spatial`, 102 rows | 0.912 | 0.922 |
| `gemm`, 83 rows | 0.961 | 0.964 |
| `trsv` in blocks of 32, ColumnMajor, FLOAT32 4096 | 1.188 | 0.932 |
| `trsv` in blocks of 64, ColumnMajor, FLOAT32 4096 | 1.151 | 0.925 |

`-disable-lsr`, which turns the pass off, solves the same rows and is refused: in one round `sparse`
went to 1.005, `gemm` to 1.008 and `linalg` to 0.920.

**Ruling: LLVM's last pass over the code stays on.** That pass, `CodeGenPrepare`, copies a
comparison to each branch that reads it, which can leave `ptxas` short of predicates. `-disable-cgp`
turns it off, and gained as much as it cost over 77 rows of sushiblas's `gemm`, each in five runs on
an idle RTX 3080 Ti (2026-12-31, the code of v0.0.4): the geometric mean went from 0.975 to 0.977 of
DPC++'s time.

**Ruling: a shape names the kernel's call once.** An inlined body is copied to each place that calls
it, so a shape with two paths to the kernel would double its code. The shapes compute the indices of
each path first and join before the call.

**Ruling: a kernel makes no aliasing promise in v0.1.0.** The kernel object arrives as one
parameter, so no pointer in it can carry `noalias`, and the optimiser cannot move a load past a
store made through another pointer. DPC++ accepts `[[intel::kernel_args_restrict]]` on a kernel for
that promise. A kernel property can add it later without breaking a caller, and its gain on the
consumers' kernels is unmeasured (COMPILATION, Open question 9). Decided on 2026-12-19 under the
owner's delegation.

## Facts fixed at compile time

The optimiser removes a load, a branch or a division only when the value is a constant in the
kernel. SushiSYCL passes on every such fact the program states.

**Ruling: a group size fixed by the program is a constant in the kernel and in the PTX.** A kernel
gives it as the kernel property `work_group_size<N...>`. `local_range` then returns a constant and
reads no register, group algorithms unroll for that size, and `ptxas` receives `.reqntid`, which
lets it assume the block size. The clang 23 nightly ignores `reqd_work_group_size` on a function
marked `sycl_kernel_entry_point`, with a warning, so the attribute cannot carry the size.
The NVPTX target emits one inline PTX comment in the entry's body, `//
sushisycl.required_group_size 32 4 1`, and the driver, which reads the `.entry` lines for the kernel
names already, writes `.reqntid 32, 4, 1` after that entry's parameters. A probe showed the comment
surviving `-O3` in C++17 and C++26 and `ptxas` accepting the result. A launch whose group size
differs throws `errc::nd_range`. A kernel type states its sizes in the direct tier, by a
specialisation of `KernelNeeds`, and the kernel properties (EXTENSIONS) are one source of it.

**Ruling: SPIR-V gets a kernel's sizes from calls the driver removes.** The front end writes no
kernel metadata, from which `llvm-spirv` would take the execution modes `LocalSize` and
`SubgroupSize`, and the inline assembly of SPIR-V needs an extension INTEL_TOOLS leaves off. The
entry calls an empty function whose template arguments are the size, and no optimiser removes the
call: the function is marked `optnone`, so nothing is concluded from its body. The driver follows
the calls from each entry point, writes the modes and leaves the calls out. No Intel GPU has run the
result yet.

**Ruling: the target's properties are constants.** The architecture, the sub-group size where the
hardware fixes it, and the parameter limit are `static constexpr` members of `CurrentTarget`, so
`if constexpr` drops the code of other targets before the optimiser runs, in every language mode.

**Ruling: SYCL ids are to be assumed to fit in `int`, in device code only (phase 15).** Only the
flag in the image format exists; no driver sets it, no kernel gets the assumption and no launch is
checked. The library is to state it with `__builtin_assume` where an id is read, as DPC++ does by
default, so that division and remainder of an id can use 32-bit instructions, and
`-fno-sycl-id-queries-fit-in-int` is to remove it. A device image belongs to one source, so sources
with different flags cannot mix there. The linker merges a host pass's inline functions across
sources, which could give one source the other's assumption, so host code makes none. The image
records the assumption, and a launch whose range or its total exceeds `INT_MAX` is then to throw
`errc::invalid` before it reaches the device.

**Ruling: a check that can run at compile time does.** The parameter size, device copyability, the
rank of a group size and the operators a reduction accepts are `static_assert`s with a message that
names the limit, so a mistake costs a compile and never a launch.
