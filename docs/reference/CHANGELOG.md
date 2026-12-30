# Changelog

## Unreleased

- 2026-12-30 — nvptx_target: Improved loops whose length a kernel reads at run time by up to 2.3 times on NVIDIA GPUs: clang optimises the code twice, and loops end as `ptxas` unrolls them (`ptx_loop_ends.cpp`).
- 2026-12-30 — cmake: Improved every `std::atomic` of the runtime on Windows, where clang++ 23 made each load and store a function call: sushicore 0.32.2 compiles with `-mcx16` (`cli/pyproject.toml`).
- 2026-12-30 — launch: Improved the launch of a plain range that fills its groups on a GPU: its kernel no longer compares each work-item with the end of the range (`launch.hpp`, `kernel_entry.hpp`).
- 2026-12-30 — cli: Added intel/llvm to `sy setup --toolchain intel-llvm`, whose clang++ the kernels of a GPU are compiled with (`cli/sushistack.deps.toml`).
- 2026-12-30 — cli: Added the fetch of NVIDIA's `ptxas`, libdevice and `cuda.h` to `sy setup`, from two pinned archives, for a machine that compiles for an NVIDIA GPU (`cli/sushistack.deps.toml`).

## v0.0.2 — 2026-12-30

- 2026-12-30 — workflows: Added the installed tree for Windows and Linux to every release, as an archive with its SHA-256; `sy package` writes one from a build tree (`SushiSYCLPackaging.cmake`, `release.yml`).
- 2026-12-29 — hip: Fixed waits on Windows ending well after a reset of the driver, with the commands before them never run; they answer `Status::DeviceLost` (`completion_tickets.hpp`).
- 2026-12-29 — hip: Fixed `usm_shared_allocations` missing on AMD GPUs without managed pages, such as every one on Windows, where shared memory works from the host's memory (`hip_traits.cpp`).
- 2026-12-28 — benchmarks: Measured the compile times again in Release and recorded the launch benchmark, with the raw output of both (`BENCHMARKS.md`).
