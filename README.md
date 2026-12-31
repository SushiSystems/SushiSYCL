# SushiSYCL

[![CI](https://github.com/SushiSystems/SushiSYCL/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/SushiSystems/SushiSYCL/actions/workflows/ci.yml)

SushiSYCL is a SYCL 2020 implementation for Windows and Linux, written in C++26 for the Sushi
libraries that run on a GPU through SYCL: SushiRuntime, SushiBLAS, SushiAI and SushiEngine.

SushiRuntime, SushiBLAS and SushiAI pass their tests on it, on the CPU under both systems and on an
NVIDIA GPU under Windows; [`FIRST_RELEASE`](docs/design/FIRST_RELEASE/README.md) holds the runs and
their exceptions. SushiEngine has only been tried on a version before the first release.

A program that includes `<sycl/sycl.hpp>` and uses queues, kernels over a range or in work-groups,
buffers and USM runs on the CPU and on an NVIDIA GPU. It can be written in C++17 to C++26 and can
share memory and semaphores with Vulkan. Its kernels compile for AMD and Intel GPUs too and have not
run on one yet.

| Path | Holds |
| --- | --- |
| [`docs/design/`](docs/design/README.md) | What each part is meant to be, why, and which phases of it are built |
| `modules/` | The library, one folder per module; [`docs/README.md`](docs/README.md) lists them |
| [`applications/sushisycl_cxx/`](applications/sushisycl_cxx/README.md) | `sushisycl++`, the compiler launcher for sources with kernels |
| [`applications/benchmarks/`](applications/benchmarks/README.md) | Programs that measure several modules at once, run by `sy bench <name>` |
| [`tests/`](tests/README.md) | The tests, in the same folders as `modules/`, and a consumer of the installed package |
| [`cli/`](cli/README.md) | `sy`, the command that builds, tests and checks |

## Build

### Standalone

With Git, Python 3.11, CMake 3.29 and clang 17 or later, and Ninja on Windows:

```bash
git clone https://github.com/SushiSystems/SushiSYCL.git
cd SushiSYCL
pip install -e ./cli                                    # puts sy on the path
sy setup                                                # fetches SushiLog, the one library it links
sy build                                                # a debug build, in build/default-debug/
sy test --package                                       # the tests and the installed package
```

The tests that compile kernels need clang 23; without it the build leaves them out. Kernels for a GPU
need the clang++ of intel/llvm.

### With SushiHub

`hub add sushisycl` and `hub install-cli sushisycl`, or `hub link sushisycl <path>` for a checkout
you already have. [`docs/getting_started/INSTALL.md`](docs/getting_started/INSTALL.md) has the
prerequisites of both ways, and [`BUILD_AND_TEST.md`](docs/getting_started/BUILD_AND_TEST.md) the
options of `sy build` and `sy test`.

## Benchmarks

Compiling one file of SushiRuntime 0.12.0, Release, on a Ryzen 5 7600X under Windows on 2026-12-28,
beside DPC++ (clang 21). The numbers are processor time, medians of five, without the link that
DPC++ needs for the GPU's code:

| Source | DPC++ | SushiSYCL |
| --- | --- | --- |
| `runtime_context.cpp`, no kernel | 4.34 s | 4.00 s |
| `runtime_probe_kernels.cpp`, the library's own kernels | 7.97 s | 2.88 s |
| `test_dynamic.cpp`, test kernels | 22.56 s | 14.56 s |
| `test_graph.cpp`, test kernels | 25.34 s | 16.86 s |

On version 0.0.1, launching an empty kernel on an RTX 3080 Ti took 4.23 µs through a `sycl::queue` and
3.90 µs through the CUDA driver's own function. [`BENCHMARKS.md`](docs/reference/BENCHMARKS.md) has the
method, the flags of both compilers and every way to launch.

In 7 of 77 rows of SushiBLAS's matrix products this version is slower than DPC++ by more than the
larger of 2% and the spread of DPC++'s runs. In SushiRuntime's graph benchmark, last run on version
0.0.4, 2 of 82 rows are. [`FIRST_RELEASE`](docs/design/FIRST_RELEASE/README.md) lists them.

## Documentation

The manual starts at [`docs/README.md`](docs/README.md); contributors read
[`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md).

## Licence

SushiSYCL is open source under the Apache License 2.0; see [`LICENSE`](LICENSE). The components it
uses are listed in [`NOTICE.md`](NOTICE.md).
