# Benchmarks

**Describes:** `applications/benchmarks/compile_time/`, `applications/benchmarks/launch/`

Two costs of SushiSYCL 0.0.1 on one machine: compiling a file of SushiRuntime, beside DPC++, and launching
a kernel, beside the CUDA driver's own function.

On the three files with kernels SushiSYCL takes 0.36, 0.65 and 0.67 of DPC++'s processor time. On the
file without kernels the ranges overlap, and neither is ahead. A launch through the shortcut of a
`sycl::queue` takes 4.23 µs, where a loop over `cuLaunchKernel` takes 3.90 µs.

## Test bed

| Component | Configuration |
| --- | --- |
| Date | 2026-12-28 |
| CPU and GPU | AMD Ryzen 5 7600X, 12 logical processors; NVIDIA GeForce RTX 3080 Ti, driver 621.47 |
| Host OS | Windows 10 IoT Enterprise LTSC 2021, build 19044 |
| SushiRuntime | 0.12.0 at `0b995e31`, Release: `-O3`, C++17 |
| DPC++ | Intel LLVM clang++ 21.0.0 (`d5f649b`), `-fsycl-targets=spir64,nvidia_gpu_sm_86` |
| SushiSYCL | `compile_time`: the Release package at `1895c2f`, whose code differs from 0.0.1 in the version number alone, `-fsycl-targets=nvidia_gpu_sm_86,host`, kernels read by clang++ 23.1.1 (`88b17fd`), other sources by the clang++ of the DPC++ row. `launch`: 0.0.1 |

No other build or test ran beside the measurements. An editor and an idle browser were open.

## Compiling one file

### Reproduce

SushiRuntime is built once with each toolchain, which writes the compile lines and the generated
headers:

```bash
sr build --type release                                                  # DPC++, build/default-release
SR_SYCL_TOOLCHAIN=sushisycl SR_SUSHISYCL_ROOT=<SushiSYCL package> sr build --type release
```

Then, from SushiSYCL's checkout, `sy build --benchmarks --type release` and:

```bash
sy bench compile_time --type release -- \
    --tree dpcpp=<SushiRuntime>/build/default-release \
    --tree sushisycl=<SushiRuntime>/build/sushisycl-release \
    --launcher "sushisycl=<SushiSYCL package>/bin/sushisycl++ --front-end <clang++ 23> --launch" \
    --source runtime_context.cpp \
    --source runtime_probe_kernels.cpp \
    --source test_dynamic.cpp \
    --source test_graph.cpp \
    --samples 5 --results sushiruntime_release.txt
```

The file is kept as
[`results/sushiruntime_release.txt`](../../applications/benchmarks/compile_time/results/sushiruntime_release.txt).
The benchmark's [README](../../applications/benchmarks/compile_time/README.md) describes its options.

### Method

Every number is processor time: what the compiler and the programs it starts take on all processors, from a
Windows job object. The benchmark takes five samples of each compile, one compile of each line in turn. A cell
has the median and, in parentheses, the least and the most. Lower is better. Some samples took up to 1.7 times
the median; the cause was not measured.

The two sides do different work for the same use, kernels that run on the CPU and on the GPU:

- DPC++ compiles kernels to SPIR-V for the CPU and to bitcode for the GPU, and makes the GPU's
  machine code when the program is linked. That link is not in these numbers.
- SushiSYCL compiles kernels into the host's object and finishes the GPU's machine code there.
- Each reads kernels with its own version of clang.

### Results

| Source | DPC++ | SushiSYCL | SushiSYCL / DPC++ |
| --- | --- | --- | --- |
| `runtime_context.cpp`, no kernel | 4.34 s (4.22–6.00) | 4.00 s (3.83–6.81) | 0.92 |
| `runtime_probe_kernels.cpp`, the library's own kernels | 7.97 s (7.41–13.16) | 2.88 s (2.73–4.58) | 0.36 |
| `test_dynamic.cpp`, test kernels | 22.56 s (22.34–35.52) | 14.56 s (14.39–22.91) | 0.65 |
| `test_graph.cpp`, test kernels | 25.34 s (23.91–27.70) | 16.86 s (15.97–18.75) | 0.67 |

The last column is SushiSYCL's median divided by DPC++'s; below 1 SushiSYCL takes less.

## Launching a kernel

`sy bench launch --type release` launches one group of 64 work-items of an empty kernel 200 times a sample,
100 samples of each way, the ways in turn. It ran three times. A cell has the median of the three runs' medians
and, in parentheses, the least and the most of them, in microseconds per launch. Their output:
[first](../../applications/benchmarks/launch/results/rtx_3080_ti_windows_run_1.txt),
[second](../../applications/benchmarks/launch/results/rtx_3080_ti_windows_run_2.txt) and
[third](../../applications/benchmarks/launch/results/rtx_3080_ti_windows_run_3.txt), and the benchmark's
[README](../../applications/benchmarks/launch/README.md) describes the six ways.

| Way | Until the last call returned | Until the last kernel ended |
| --- | --- | --- |
| `bare_cuLaunchKernel`, a loop over the driver's function | 3.90 µs (3.85–3.92) | 3.99 µs (3.95–3.99) |
| `core_launch`, `SushiSYCL::launch`, no lock and no event | 4.05 µs (4.02–4.06) | 4.12 µs (4.12–4.13) |
| `sycl_parallel_for`, the shortcut of an in-order queue | 4.23 µs (4.17–4.35) | 4.30 µs (4.23–4.40) |
| `sycl_nd_launch`, the enqueue function | 4.38 µs (4.27–4.46) | 4.42 µs (4.31–4.50) |
| `sycl_submit_pointer`, a command group with a USM pointer | 4.21 µs (4.15–4.30) | 4.26 µs (4.22–4.34) |
| `sycl_submit_accessor`, a command group with an accessor | 4.81 µs (4.73–4.82) | 4.85 µs (4.77–4.87) |

## Known gaps

- The links are not measured by the benchmark. `sr build --report` prints them for one build; the page
  [COMPILE_SPEED](../design/COMPILATION/COMPILE_SPEED.md#sushiruntimes-debug-build) has those of
  each toolchain in Debug.
- No header is precompiled for the files with kernels on either side. `PRECOMPILED_FROM` of
  `add_sycl_to_target()` gives them one on SushiSYCL, and SushiRuntime does not use it.
- DPC++'s launch is not measured beside these.
