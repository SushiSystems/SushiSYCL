# Benchmarks

**Describes:** `applications/benchmarks/compile_time/`

What compiling one file costs with SushiSYCL and with DPC++, on the sources of SushiRuntime. Every
number is processor time: what the compiler and the programs it starts take on all processors.

SushiSYCL takes 0.56 of DPC++'s time on the file with the library's own kernels and 0.82 on a file
without kernels, where the two differ in the header alone. On the two files of tests with many
kernels the ranges overlap, and neither is ahead.

## Reproduce

SushiRuntime is built once with each toolchain, which writes the compile lines and the generated
headers:

```bash
sr build                                                        # DPC++, build/default-debug
SR_SYCL_TOOLCHAIN=sushisycl SR_SUSHISYCL_ROOT=<SushiSYCL package> \
    sr build --build-dir build/sushisycl-debug
```

Then, from SushiSYCL's checkout, `sy build --benchmarks` and:

```bash
sy bench compile_time --type debug -- \
    --tree dpcpp=<SushiRuntime>/build/default-debug \
    --tree sushisycl=<SushiRuntime>/build/sushisycl-debug \
    --launcher "sushisycl=<SushiSYCL package>/bin/sushisycl++ --front-end <clang++ 23> --launch" \
    --source runtime_context.cpp \
    --source runtime_probe_kernels.cpp \
    --source test_dynamic.cpp \
    --source test_graph.cpp \
    --samples 5 --results sushiruntime_debug.txt
```

The file is kept as
[`results/sushiruntime_debug.txt`](../../applications/benchmarks/compile_time/results/sushiruntime_debug.txt).
The benchmark's [README](../../applications/benchmarks/compile_time/README.md) describes its options.

## Test bed

| Component | Configuration |
| --- | --- |
| Date | 2026-12-25 |
| CPU | AMD Ryzen 5 7600X, 12 logical processors |
| Host OS | Windows 10 IoT Enterprise LTSC 2021, build 19044 |
| SushiRuntime | 0.10.0 at `11201881`, Debug: host code at `-O0`, C++17 |
| DPC++ | Intel LLVM clang++ 21.0.0 (`d5f649b`), `-fsycl-targets=spir64,nvidia_gpu_sm_86`, device code at `-O3` |
| SushiSYCL | 0.0.0 at `1234fde`, its Debug package, `-fsycl-targets=nvidia_gpu_sm_86,host`; kernels read by the clang++ 23.0.0 nightly of 2026-07-26 (`d169ba4`), other sources by the clang++ of the DPC++ row |

## Method

The benchmark takes five samples of each compile, one compile of each line in turn. A sample is the
processor time of the compiler and its children, from a Windows job object. Every compile ended with
exit code 0; the benchmark stops at one that does not. A cell has the median and, in parentheses, the
least and the most. Lower is better.

Another build kept all processors busy during the run, which lengthens both toolchains' times by the
share of a core that two threads lose to each other. The ranges show what is left of that.

The two sides do different work for the same use, kernels that run on the CPU and on the GPU:

- DPC++ compiles kernels to SPIR-V for the CPU and to bitcode for the GPU, and makes the GPU's
  machine code when the program is linked. That link is not in these numbers.
- SushiSYCL compiles kernels into the host's object and finishes the GPU's machine code there.
- Each reads kernels with its own version of clang.

## Results

### One file of SushiRuntime, Debug

| Source | DPC++ | SushiSYCL | SushiSYCL / DPC++ |
| --- | --- | --- | --- |
| `runtime_context.cpp`, no kernel | 5.11 s (4.30–5.64) | 4.17 s (3.36–4.59) | 0.82 |
| `runtime_probe_kernels.cpp`, the library's own kernels | 12.20 s (10.33–12.97) | 6.88 s (4.73–7.42) | 0.56 |
| `test_dynamic.cpp`, test kernels | 27.58 s (19.67–29.78) | 26.11 s (16.12–28.34) | 0.95 |
| `test_graph.cpp`, test kernels | 30.58 s (19.55–36.02) | 31.09 s (19.94–36.31) | 1.02 |

The last column is SushiSYCL's median divided by DPC++'s; below 1 SushiSYCL takes less.

## Known gaps

- The links are not measured by the benchmark. `sr build --report` prints them for one build; the page
  [COMPILE_SPEED](../design/COMPILATION/COMPILE_SPEED.md#sushiruntimes-debug-build) has those of
  each toolchain.
- `test_dynamic.cpp` and `test_graph.cpp` gain nothing here. In the version of `sushisycl++` these
  runs measured, the host pass and the GPU's take about half of the time each, one after the other
  ([measured](../design/COMPILATION/COMPILE_SPEED.md#sushiruntimes-debug-build) on
  `test_graph.cpp`). The driver runs them side by side today, and the files were not timed again.
  Phase 8 of [COMPILATION](../design/COMPILATION/README.md) is the work on compile
  speed.
- No header is precompiled for the files with kernels on either side. `PRECOMPILED_FROM` of
  `add_sycl_to_target()` gives them one on SushiSYCL, and SushiRuntime does not use it.
