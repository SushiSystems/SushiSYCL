# current_target

`SushiSYCL/current_target/current_target.hpp` declares `SushiSYCL::CurrentTarget`, the target of the
compiler pass that includes it. Kernel-side code calls the target through this name alone.

A pass for a device defines `__SUSHISYCL_TARGET_HEADER__` as the header that declares
`CurrentTarget` for it. Without the macro the pass compiles for the host and takes
`SushiSYCL/target_host/current_target.hpp`. A target that lacks something of
`is_target_intrinsics_v` stops the compiler with one line.

A new target is a module with such a header; this one does not change.

The module depends on `target_contract` and `target_host`.

The tests are in `tests/device/current_target/`.
