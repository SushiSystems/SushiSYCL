# SushiSYCL manual

SushiSYCL is a SYCL 2020 implementation in C++26 for the SYCL libraries of the Sushi stack. The
repository holds its design, the compiler launcher `sushisycl++`, and the runtime's plugin loading,
device discovery, in-order queue and host backend; no SYCL header exists yet.

## Getting started

- [`getting_started/INSTALL.md`](getting_started/INSTALL.md): the two ways to install, standalone
  and with SushiHub.
- [`getting_started/BUILD_AND_TEST.md`](getting_started/BUILD_AND_TEST.md): installing `sy`,
  building, testing and checking.

## Reference

- [`reference/CHANGELOG.md`](reference/CHANGELOG.md)
- [`reference/GLOSSARY.md`](reference/GLOSSARY.md)
- [`backlog/README.md`](backlog/README.md)

## Working on SushiSYCL

- [`CONTRIBUTING.md`](CONTRIBUTING.md): what a change contains and how it lands.
- [`DOCUMENTATION_STYLE_GUIDE.md`](DOCUMENTATION_STYLE_GUIDE.md)
- [`design/README.md`](design/README.md) and [`backlog/README.md`](backlog/README.md)
- The tests: [`tests`](../tests/README.md) and [`tests/package`](../tests/package/README.md); the
  CLI: [`cli`](../cli/README.md), its tests [`cli/tests`](../cli/tests/README.md); the checkers:
  [`tools`](../tools/README.md).

## Modules

- foundation: [`version`](../modules/foundation/version/README.md),
  [`status`](../modules/foundation/status/README.md),
  [`logging`](../modules/foundation/logging/README.md),
  [`dynamic_library`](../modules/foundation/dynamic_library/README.md),
  [`cpu_info`](../modules/foundation/cpu_info/README.md),
  [`worker_pool`](../modules/foundation/worker_pool/README.md),
  [`device_image`](../modules/foundation/device_image/README.md)
- device: [`target_host`](../modules/device/target_host/README.md)
- runtime: [`device_info`](../modules/runtime/device_info/README.md),
  [`backend_interface`](../modules/runtime/backend_interface/README.md),
  [`plugin_loader`](../modules/runtime/plugin_loader/README.md),
  [`device_selection`](../modules/runtime/device_selection/README.md),
  [`kernel_slots`](../modules/runtime/kernel_slots/README.md),
  [`kernel_registry`](../modules/runtime/kernel_registry/README.md),
  [`submission`](../modules/runtime/submission/README.md),
  [`recording_backend`](../modules/runtime/recording_backend/README.md),
  [`usm`](../modules/runtime/usm/README.md),
  [`runtime_root`](../modules/runtime/runtime_root/README.md)
- backend: [`host`](../modules/backend/host/README.md)
- compiler: [`driver`](../modules/compiler/driver/README.md),
  [`host_target`](../modules/compiler/host_target/README.md)
- direct: [`commands`](../modules/direct/commands/README.md),
  [`launch_shapes`](../modules/direct/launch_shapes/README.md),
  [`kernel_entry`](../modules/direct/kernel_entry/README.md),
  [`launch`](../modules/direct/launch/README.md),
  [`memory_commands`](../modules/direct/memory_commands/README.md)
- The program [`sushisycl++`](../applications/sushisycl_cxx/README.md)
