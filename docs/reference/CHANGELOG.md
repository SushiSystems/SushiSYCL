# Changelog

## Unreleased

## v0.0.4 — 2026-12-30

- 2026-12-30 — device_math: Fixed `std::complex` in GPU kernels: on Linux no product, quotient or function such as `std::exp` compiled, on Windows no exponential, trigonometric or hyperbolic one (`complex_library.hpp`).
