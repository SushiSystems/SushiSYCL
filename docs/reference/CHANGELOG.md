# Changelog

## Unreleased

- 2026-12-23 — cli: Fixed a second `sy test --package` on one tree refusing its own consumer build as another checkout (`cli/sushisycl/services/project.py`).
- 2026-12-23 — ci: Built the Windows job with clang++ from LLVM 23.1.3 instead of `cl` (`.github/workflows/ci.yml`, `.github/actions/setup-sy/action.yml`).
- 2026-12-23 — cli: Fixed `sy` reading `SP_*` environment variables where the documentation and CI set `SY_*`, such as `SY_CXX` (`cli/sushisycl/config.py`).
- 2026-12-23 — version: Added `runtime_version()`, so the shared library has a source and configures again (`modules/foundation/version/source/version.cpp`).
- 2026-12-23 — cli: Raised sushicore to 0.26.0 with the other repositories of the stack (`cli/pyproject.toml`).
- 2026-12-22 — cli: Listed `backlog`, `design` and `map` under a Records panel on the help screen (`cli/sushisycl/cli.py`).
- 2026-12-19 — design: Designed the direct interface, SushiSYCL's own interface in the house style, and rebuilt the SYCL queue, events and failures on it (`docs/design/API/`).
- 2026-12-19 — backlog: Opened the areas and filed the owner decisions the design waits on and two CI entries (`docs/backlog/`).
- 2026-12-19 — design: Decided the scope and acceptance runs of v0.1.0 (`docs/design/FIRST_RELEASE/README.md`).
- 2026-12-19 — design: Wrote the topics of compilation, device library, API, runtime, backends, graph and extensions with their phases (`docs/design/`).
- 2026-12-19 — repository: Created SushiSYCL from the Sushi Systems skeleton: the `sy` CLI, the C++26 build policy, the version module at 0.0.0 and the package test (`cli/`, `cmake/`, `modules/foundation/version/`, `tests/package/`).
