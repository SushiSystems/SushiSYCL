# SushiSYCL

[![CI](https://github.com/SushiSystems/SushiSYCL/actions/workflows/ci.yml/badge.svg?branch=main)](https://github.com/SushiSystems/SushiSYCL/actions/workflows/ci.yml)

SushiSYCL is a SYCL 2020 implementation for Windows and Linux, written in C++26 for the Sushi
libraries that run on a GPU through SYCL: SushiRuntime, SushiBLAS, SushiAI and SushiEngine.

It is under construction. A program that includes `<sycl/sycl.hpp>` and uses queues, kernels over a
range or in work-groups, buffers and USM runs on the CPU. The parts for NVIDIA, AMD and Intel GPUs
are written and have not run yet. Version 0.1.0 will be the release on which those four libraries
build and pass their tests, on the CPU and on an NVIDIA GPU. It is designed for programs in C++17 to
C++26, with buffers beside USM and with memory and semaphores shared with Vulkan.
[`docs/design/FIRST_RELEASE/`](docs/design/FIRST_RELEASE/README.md) lists the runs that accept it.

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

With Git, Python 3.11, CMake 3.29 and clang 17 or later:

```bash
git clone https://github.com/SushiSystems/SushiSYCL.git
cd SushiSYCL
pip install -e ./cli                                    # puts sy on the path
sy setup                                                # fetches SushiLog, the one library it links
sy build                                                # a debug build, in build/default-debug/
sy test --package                                       # the tests and the installed package
```

The tests that compile kernels need clang 23; without it the build leaves them out.

### With SushiHub

`hub add sushisycl` and `hub install-cli sushisycl`, or `hub link sushisycl <path>` for a checkout
you already have. [`docs/getting_started/INSTALL.md`](docs/getting_started/INSTALL.md) has the
prerequisites and the PowerShell form of both ways, and
[`docs/getting_started/BUILD_AND_TEST.md`](docs/getting_started/BUILD_AND_TEST.md) the options of
`sy build` and `sy test`.

## Status

Version 0.0.0; nothing is released. CI builds and tests every push on Windows, on Linux for
x86-64 and AArch64, and on Linux also under AddressSanitizer, UBSan and ThreadSanitizer.

Built and tested on the CPU:

- `sushisycl++` compiles C++ sources with kernels for the host CPU.
- `<sycl/sycl.hpp>` has platforms, devices, selectors, contexts, in-order and out-of-order queues,
  command groups, events, `parallel_for` over a `range` and an `nd_range`, `single_task`, copies,
  fills, the USM functions and `usm_allocator`, exceptions and asynchronous handlers. It compiles
  from C++17 to C++26;
  [`tests/umbrella/spec_headers/test_sycl.cpp`](tests/umbrella/spec_headers/test_sycl.cpp) holds
  whole programs.
- A kernel with work-groups has barriers, sub-groups of 32, broadcasts, shifts, reductions and scans
  over a group or an array, asynchronous copies, `local_accessor` and `group_local_memory`.
- `atomic_ref` works on integers, floating-point numbers and pointers, and a `parallel_for` takes
  any number of `sycl::reduction` objects.
- `vec` with its swizzles, `marray`, `half` and the math functions of SYCL work in kernels and on
  the host, on numbers and on vectors.
- `host_task` runs C++ between the commands of a queue.
- `sycl::buffer` and accessors order commands by the data they use and move that data between
  memories.

Written, and so far only parsed by the compiler, never built or run:

- The device targets, device libraries and plugins for CUDA, HIP and Level Zero.
- Graphs that record commands and replay them, memory and semaphores shared with Vulkan, peer
  access, cooperative matrices, kernel properties and forward progress guarantees.
- Executable kernel bundles, `sycl::span` and reductions over one.
- The benchmark that times a launch beside `cuLaunchKernel`.

Left out: images and samplers, `sycl::stream`, specialization constants, native handles, and kernel
bundles in any other state.

`sy design list` prints the open phases of each part. The open defects and tasks are in
[`docs/backlog/README.md`](docs/backlog/README.md).

## Documentation

The manual starts at [`docs/README.md`](docs/README.md); contributors read
[`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md).

## Licence

SushiSYCL is open source under the Apache License 2.0; see [`LICENSE`](LICENSE). The components it
uses are listed in [`NOTICE.md`](NOTICE.md).
