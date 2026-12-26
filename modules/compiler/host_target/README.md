# host_target

An internal module: `applications/sushisycl_cxx` puts it in the target table of `sushisycl++` and no
consumer includes its header.

- `SushiSYCL/host_target/host_target.hpp`: `HostTarget`, the target `host`. Its kernels are ordinary
  functions of the host pass, so it needs no pass of its own. It asks that pass for one macro,
  `__SUSHISYCL_HOST_TARGET__`, which makes a launch instantiate the kernel for the CPU.

`host` is part of both `this-machine` and `any-machine`.

The module depends on `driver` for the `DeviceTarget` interface.
