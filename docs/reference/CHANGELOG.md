# Changelog

## Unreleased

- 2026-12-23 — ci: Built the Linux jobs with clang 23 from apt.llvm.org, whose key is checked, so the kernel tests run there (`.github/actions/setup-sy`).
- 2026-12-23 — driver: Added `sushisycl++`, which compiles sources with kernels for the `host` target and hands other lines to their compiler (`modules/compiler/`, `applications/sushisycl_cxx/`).
- 2026-12-23 — build: Added `SY_FRONT_END`, the clang 23 that compiles the tests with kernels, in C++17 and C++26 (`cmake/SushiSYCLKernels.cmake`).
- 2026-12-23 — design: Set `--launch` to mark the launcher form, a refusal for lines the driver does not understand and for clang before 23 (`docs/design/COMPILATION/README.md`).
- 2026-12-23 — build: Fixed the runtime library linking every internal module; it links those its own modules depend on (`cmake/SushiSYCLModule.cmake`).
- 2026-12-23 — build: Stopped scanning sources for C++ modules, which no source is and the provisioned clang cannot do (`CMakeLists.txt`).
- 2026-12-23 — build: Fixed `SushiSYCL::SushiSYCL` forcing C++26 on its consumers; the floor is C++17 and the package test builds both (`cmake/SushiSYCLLibrary.cmake`, `tests/package/`).
- 2026-12-23 — cli: Fixed `sy` ignoring the clang and the GoogleTest SushiHub installed, so a build could take the copy of a conda on PATH (`cli/sushisycl/`, `cmake/SushiSYCLTests.cmake`).
- 2026-12-23 — device_image: Added the device image format, version 1, with its writer and reader, as the first internal module (`modules/foundation/device_image/`).
- 2026-12-23 — build: Added `INTERNAL` modules, static libraries whose headers are not installed (`cmake/SushiSYCLModule.cmake`).
- 2026-12-23 — cli: Raised sushicore to 0.27.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-23 — design: Set precompiled headers to hold their instantiated templates and recorded compile times beside intel-llvm's (`docs/design/COMPILATION/COMPILE_SPEED.md`).
- 2026-12-23 — design: Recorded the spike's launch times beside intel-llvm's on the RTX 3080 Ti and a field layout difference on Windows (`docs/design/FIRST_RELEASE/README.md`).
- 2026-12-23 — cli: Fixed a second `sy test --package` on one tree refusing its own consumer build as another checkout (`cli/sushisycl/services/project.py`).
- 2026-12-23 — design: Set the device pass to read a light `<intrin.h>` on Windows and to skip sources without a kernel, from a measured spike (`docs/design/COMPILATION/COMPILE_SPEED.md`).
- 2026-12-23 — ci: Built the Windows job with clang++ from LLVM 23.1.3 instead of `cl` (`.github/workflows/ci.yml`, `.github/actions/setup-sy/action.yml`).
- 2026-12-23 — design: Added buffers and accessors to v0.1.0, with a region map per buffer and no cost on the USM path (`docs/design/RUNTIME/BUFFERS.md`, `docs/design/API/README.md`).
- 2026-12-23 — design: Added Vulkan timeline and binary semaphores to external memory, with signals that are never skipped (`docs/design/EXTENSIONS/EXTERNAL_RESOURCES.md`).
- 2026-12-23 — design: Set C++17 as the floor of every public header of both interfaces and one runtime library for every Windows build configuration (`docs/design/API/`).
- 2026-12-23 — design: Replaced the call-site template tag, which C++17 rejects, with a local memory primitive that gives every call its own memory (`docs/design/DEVICE_LIBRARY/README.md`).
- 2026-12-23 — design: Planned a precompiled header per pass, a header budget and fixed group sizes in the PTX from measured compile times (`COMPILE_SPEED.md`, `CODE_GENERATION.md`).
- 2026-12-23 — design: Put a spike before slice A and moved the launch and compile measurements to slice B (`docs/design/FIRST_RELEASE/README.md`).
- 2026-12-23 — cli: Fixed `sy` reading `SP_*` environment variables where the documentation and CI set `SY_*`, such as `SY_CXX` (`cli/sushisycl/config.py`).
- 2026-12-23 — version: Added `runtime_version()`, so the shared library has a source and configures again (`modules/foundation/version/source/version.cpp`).
- 2026-12-23 — cli: Raised sushicore to 0.26.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-22 — cli: Listed `backlog`, `design` and `map` under a Records panel on the help screen (`cli/sushisycl/cli.py`).
- 2026-12-20 — design: Closed design gaps with single-implementation C++17–C++26 ODR headers, executable kernel bundles, dedicated-thread host cooperative launches, sanitiser fiber hooks and tightened v0.1.0 scope (`docs/design/`).
- 2026-12-19 — design: Accepted the tiers, the SYCL surface, the runtime root, the front end and the direct interface, and kept backend work out of binary load, unload and exit (`docs/design/`).
- 2026-12-19 — design: Decided that every device pass compiles at -O3 with fused multiply-adds and line tables whatever the host's flags, and inlines the kernel body into its entry point (`docs/design/COMPILATION/`).
- 2026-12-19 — design: Planned AMD and Intel targets after v0.1.0: code objects from LLVM, SPIR-V from the translator, and hip and level_zero plugins (`docs/design/COMPILATION/`, `docs/design/BACKENDS/`, `docs/design/DEVICE_LIBRARY/`).
- 2026-12-19 — design: Decided `sy setup` fetches ptxas, libdevice and cuda.h from pinned CUDA 12.9 archives and the cuda plugin declares the driver API, so nothing needs a CUDA install (`docs/design/COMPILATION/`, `docs/design/BACKENDS/`).
- 2026-12-19 — design: Designed the direct interface, SushiSYCL's own interface in the house style, and rebuilt the SYCL queue, events and failures on it (`docs/design/API/`).
- 2026-12-19 — backlog: Opened the areas and filed the owner decisions the design waits on and two CI entries (`docs/backlog/`).
- 2026-12-19 — design: Decided the scope and acceptance runs of v0.1.0 (`docs/design/FIRST_RELEASE/README.md`).
- 2026-12-19 — design: Wrote the topics of compilation, device library, API, runtime, backends, graph and extensions with their phases (`docs/design/`).
- 2026-12-19 — repository: Created SushiSYCL from the Sushi Systems skeleton: the `sy` CLI, the C++26 build policy, the version module at 0.0.0 and the package test (`cli/`, `cmake/`, `modules/foundation/version/`, `tests/package/`).
