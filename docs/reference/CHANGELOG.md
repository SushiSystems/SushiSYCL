# Changelog

## Unreleased

- 2026-12-30 — device_math: Fixed `std::complex` in GPU kernels: on Linux no product, quotient or function such as `std::exp` compiled, on Windows no exponential, trigonometric or hyperbolic one (`complex_library.hpp`).

## v0.0.3 — 2026-12-30

- 2026-12-30 — nvptx_target: Improved loops whose length a kernel reads at run time by up to 2.3 times on NVIDIA GPUs: clang optimises the code twice, and loops end as `ptxas` unrolls them (`ptx_loop_ends.cpp`).
- 2026-12-30 — cli: Improved every `std::atomic` of the runtime on Windows, where clang++ 23 made each load and store a function call: sushicore 0.32.2 compiles with `-mcx16` (`cli/pyproject.toml`).
- 2026-12-30 — launch: Improved the launch of a plain range that fills its groups on a GPU: its kernel no longer compares each work-item with the end of the range (`launch.hpp`, `kernel_entry.hpp`).
- 2026-12-30 — cli: Added the install of intel/llvm 7.2.1 by `sy setup --toolchain intel-llvm`, whose clang++ the kernels of a GPU are compiled with (`cli/sushistack.deps.toml`).
- 2026-12-30 — cli: Added the fetch of NVIDIA's `ptxas`, libdevice and `cuda.h` to `sy setup`, from two pinned archives, for a machine that compiles for an NVIDIA GPU (`cli/sushistack.deps.toml`).
