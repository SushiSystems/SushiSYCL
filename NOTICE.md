# Notices

SushiSYCL is Copyright (c) 2026-present Mustafa Garip & Sushi Systems and licensed under the
Apache License 2.0; see `LICENSE`.

SushiSYCL holds no third-party code. No source is vendored in this repository, no file is
ported from third-party code, and the library links the C++ standard library, Threads, the
system's library for loading shared libraries and SushiLog only.

## Third-party components

| Component | Where | Source | Version | Licence |
| --- | --- | --- | --- | --- |
| GoogleTest | Tests only, never shipped; `cmake/SushiSYCLTests.cmake` takes the vcpkg port `gtest` or the distribution's `libgtest-dev`, else fetches the release | https://github.com/google/googletest | The installed one is not pinned here, vcpkg port 1.17.0 was read; fetched: v1.14.0, archive SHA-256 `8ad598c73ad796e0d8280b082cebd82a630d73e73cd3c70057938a6501bba5d7` | BSD-3-Clause |
| SYCL-CTS | Tests only, never shipped; `tests/package/conformance/CMakeLists.txt` fetches it for `sy conformance` and applies `sycl_cts.patch` | https://github.com/KhronosGroup/SYCL-CTS | Commit `bf70e65a62460e945390eeb25c5a267425476831` | Apache License 2.0 |
| Catch2 | Submodule `vendor/Catch2` of SYCL-CTS, fetched with it | https://github.com/catchorg/Catch2 | The commit SYCL-CTS pins | BSL-1.0 |
| OpenCL-Headers | Submodule `vendor/OpenCL-Headers` of SYCL-CTS, fetched with it | https://github.com/KhronosGroup/OpenCL-Headers | The commit SYCL-CTS pins | Apache License 2.0 |
| SushiLog | Linked by `modules/foundation/logging`; `sy` builds or reuses its package as `cli/sushistack.deps.toml` pins it | https://github.com/SushiSystems/SushiLog | v0.5.3 | Apache License 2.0, Copyright (c) 2026-present Mustafa Garip & Sushi Systems |
| sushicore | `sy` command line; `cli/pyproject.toml` | https://github.com/SushiSystems/SushiCore | `>=0.32.0` | Apache License 2.0 |
| intel/llvm | Compiles the kernels of a GPU in the tests; `sy setup --toolchain intel-llvm` downloads it, never shipped; `[intel-llvm]` in `cli/sushistack.deps.toml` | https://github.com/intel/llvm | v7.2.1, which sushicore pins | Apache License 2.0 with LLVM Exceptions |
| NVIDIA's `ptxas`, libdevice and `cuda.h` (`cuda_nvcc`, `cuda_cudart`) | Downloaded by `sy setup` on a machine that compiles for an NVIDIA GPU, never shipped; `[cuda-nvcc]` and `[cuda-cudart]` in `cli/sushistack.deps.toml` | https://developer.download.nvidia.com/compute/cuda/redist/ | 12.9.86, 12.9.79 | NVIDIA's end user licence, which `sy setup` asks for |
| typer | `sy` command line; `cli/pyproject.toml` | https://pypi.org/project/typer/ | `>=0.12` | MIT |
| rich | `sy` command line; `cli/pyproject.toml` | https://pypi.org/project/rich/ | `>=13.0` | MIT |

## Redistributed binaries

The install ships SushiLog's shared library, `sushilog.dll` or `libsushilog.so`, beside SushiSYCL's own
library and backends, under the licence and version of the table above. It ships no other binary of
another project.
