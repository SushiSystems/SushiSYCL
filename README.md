# SushiSYCL

SushiSYCL is a SYCL 2020 implementation in C++26, designed for the SYCL libraries of the Sushi
stack: SushiRuntime, SushiBLAS, SushiAI and SushiEngine.

The repository holds the design, the compiler launcher `sushisycl++` and the lower half of the
runtime so far: plugin loading, device discovery and a backend that runs kernels on the CPU. No SYCL
header exists yet. Where things are:

| Path | Holds |
| --- | --- |
| [`docs/design/`](docs/design/README.md) | The eight design topics: compilation, device library, API, runtime, backends, graph, extensions, and the first release |
| [`docs/design/FIRST_RELEASE/`](docs/design/FIRST_RELEASE/README.md) | What v0.1.0 contains and the runs that accept it |
| `modules/` | The library's modules, one folder each under its tier; [`docs/README.md`](docs/README.md) lists them |
| `applications/` | The programs: `sushisycl++`, the compiler launcher |
| `tests/` | The tests, mirroring `modules/`, and the consumer of the installed package |
| `cli/` | The `sy` command |

## Build

### Standalone

With Git, Python 3.11, CMake 3.29 and a compiler that accepts C++26:

```bash
git clone https://github.com/SushiSystems/SushiSYCL.git
cd SushiSYCL
pip install -e ./cli
sy setup                                                # fetches SushiLog at the pinned version
python -m pip install ~/.sushisystems/sources/*/*/cli   # the command that builds it
sy build --type release
sy test --label small --label medium --package
```

### With SushiHub

`hub add sushisycl` and `hub install-cli sushisycl`, or `hub link sushisycl <path>` for a checkout
you already have. [`docs/getting_started/INSTALL.md`](docs/getting_started/INSTALL.md) has the
prerequisites for both. Every build and test goes through `sy`.

## Status

Version 0.0.0: the `sy` command, the device image format, `sushisycl++`, which compiles kernels for
the host CPU, and the runtime's plugin interfaces, loader, device list and host backend, with their
tests. The runtime library exports none of it yet, and no SYCL header exists. Every design topic is open. `sy design list` prints the topics with the phases left in
each, and `sy backlog list` the open work; [`docs/backlog/README.md`](docs/backlog/README.md) counts it.

## Documentation

The manual starts at [`docs/README.md`](docs/README.md); contributors read
[`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md).

## Licence

SushiSYCL is open source under the Apache License 2.0; see [`LICENSE`](LICENSE) and
[`NOTICE.md`](NOTICE.md).
