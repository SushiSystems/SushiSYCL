# Changelog

## Unreleased

- 2026-12-31 — commands: Required `item_count()` and `indices_of()` of an index space without work-groups and `group_counts()` of one with them; an index space without them no longer launches (`is_launch_shape.hpp`).
- 2026-12-31 — commands: Computed the indices of a range of two or three dimensions without a division, by divisors the host prepares per launch (`narrow_divisor.hpp`, `numbered_range.hpp`, `item_indices.hpp`).
- 2026-12-31 — item_shapes: Counted the groups of an `nd_range` once on the host, so `get_group_range` and the place of a group divide nothing on a device (`nd_item_shape.hpp`, `nd_item.hpp`, `group_item.hpp`).
- 2026-12-31 — driver: Fixed signed sums of device code compiled on Windows, which wrapped although no line asked for it: a device pass gets `-fno-wrapv` unless the user's line says otherwise (`device_pipeline.cpp`, `host_job.cpp`).
- 2026-12-31 — nvptx_target: Kept the addresses of a loop as they were where LLVM's rewrite of them costs more registers and instructions (`nvptx_compiler.cpp`).
- 2026-12-31 — group_algorithms: Dropped the bounds check of `select_from_group`, whose result is unspecified for a work-item outside the group (`group_exchange.hpp`, `shuffle_groups.hpp`).
- 2026-12-31 — target_nvptx: Answered `any_of_group` and its relatives over a work-group with one combining barrier (`nvptx_target.hpp`).
- 2026-12-31 — device_math: Compared a `float` with itself in `sycl::isnan`, unless finite math is asked for (`bit_functions.hpp`).

## v0.0.4 — 2026-12-30

- 2026-12-30 — device_math: Fixed `std::complex` in GPU kernels: on Linux no product, quotient or function such as `std::exp` compiled, on Windows no exponential, trigonometric or hyperbolic one (`complex_library.hpp`).
