# SushiSYCL manual

SushiSYCL is a SYCL 2020 implementation in C++26 for the SYCL libraries of the Sushi stack. A
program includes `<sycl/sycl.hpp>` and is compiled by `sushisycl++`. Devices, queues, kernels over a
range or in work-groups, buffers and USM work on the CPU and on an NVIDIA GPU; the root
[`README.md`](../README.md) lists what is missing.

## Getting started

- [`getting_started/INSTALL.md`](getting_started/INSTALL.md): the two ways to install, standalone
  and with SushiHub.
- [`getting_started/BUILD_AND_TEST.md`](getting_started/BUILD_AND_TEST.md): installing `sy`,
  building, testing and checking.

## Reference

- [`reference/BENCHMARKS.md`](reference/BENCHMARKS.md)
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
  [`device_image`](../modules/foundation/device_image/README.md),
  [`fiber`](../modules/foundation/fiber/README.md)
- device: [`target_contract`](../modules/device/target_contract/README.md),
  [`target_host`](../modules/device/target_host/README.md),
  [`gpu_builtins`](../modules/device/gpu_builtins/README.md),
  [`shuffle_groups`](../modules/device/shuffle_groups/README.md),
  [`target_nvptx`](../modules/device/target_nvptx/README.md),
  [`target_amdgcn`](../modules/device/target_amdgcn/README.md),
  [`target_spirv`](../modules/device/target_spirv/README.md),
  [`current_target`](../modules/device/current_target/README.md),
  [`device_math`](../modules/device/device_math/README.md)
- runtime: [`device_info`](../modules/runtime/device_info/README.md),
  [`kernel_slots`](../modules/runtime/kernel_slots/README.md),
  [`backend_interface`](../modules/runtime/backend_interface/README.md),
  [`kernel_registry`](../modules/runtime/kernel_registry/README.md),
  [`plugin_loader`](../modules/runtime/plugin_loader/README.md),
  [`device_selection`](../modules/runtime/device_selection/README.md),
  [`submission`](../modules/runtime/submission/README.md),
  [`host_tasks`](../modules/runtime/host_tasks/README.md),
  [`recording_backend`](../modules/runtime/recording_backend/README.md),
  [`usm`](../modules/runtime/usm/README.md),
  [`runtime_root`](../modules/runtime/runtime_root/README.md),
  [`matrix_products`](../modules/runtime/matrix_products/README.md),
  [`device_architecture`](../modules/runtime/device_architecture/README.md),
  [`intel_device_info`](../modules/runtime/intel_device_info/README.md),
  [`group_progress`](../modules/runtime/group_progress/README.md),
  [`external_resources`](../modules/runtime/external_resources/README.md),
  [`peer_access`](../modules/runtime/peer_access/README.md),
  [`graph`](../modules/runtime/graph/README.md)
- backend: [`work_group_runner`](../modules/backend/work_group_runner/README.md),
  [`allocation_table`](../modules/backend/allocation_table/README.md),
  [`launch_groups`](../modules/backend/launch_groups/README.md),
  [`gpu_driver`](../modules/backend/gpu_driver/README.md),
  [`cuda_interface`](../modules/backend/cuda_interface/README.md),
  [`cuda`](../modules/backend/cuda/README.md),
  [`hip`](../modules/backend/hip/README.md),
  [`level_zero`](../modules/backend/level_zero/README.md),
  [`host`](../modules/backend/host/README.md)
- compiler: [`driver`](../modules/compiler/driver/README.md),
  [`host_target`](../modules/compiler/host_target/README.md),
  [`nvptx_target`](../modules/compiler/nvptx_target/README.md),
  [`amdgcn_target`](../modules/compiler/amdgcn_target/README.md),
  [`spirv_target`](../modules/compiler/spirv_target/README.md)
- direct: [`commands`](../modules/direct/commands/README.md),
  [`launch_shapes`](../modules/direct/launch_shapes/README.md),
  [`work_groups`](../modules/direct/work_groups/README.md),
  [`combining_tree`](../modules/direct/combining_tree/README.md),
  [`kernel_entry`](../modules/direct/kernel_entry/README.md),
  [`launch_options`](../modules/direct/launch_options/README.md),
  [`launch`](../modules/direct/launch/README.md),
  [`memory_commands`](../modules/direct/memory_commands/README.md)
- api: [`feature_macros`](../modules/api/feature_macros/README.md),
  [`library_boundary`](../modules/api/library_boundary/README.md),
  [`image_registration`](../modules/api/image_registration/README.md),
  [`exceptions`](../modules/api/exceptions/README.md),
  [`properties`](../modules/api/properties/README.md),
  [`atomics`](../modules/api/atomics/README.md),
  [`index_space`](../modules/api/index_space/README.md),
  [`group_algorithms`](../modules/api/group_algorithms/README.md),
  [`item_shapes`](../modules/api/item_shapes/README.md),
  [`memory_spaces`](../modules/api/memory_spaces/README.md),
  [`vector_types`](../modules/api/vector_types/README.md),
  [`math`](../modules/api/math/README.md),
  [`device_copyable`](../modules/api/device_copyable/README.md),
  [`event_tickets`](../modules/api/event_tickets/README.md),
  [`graph_recording`](../modules/api/graph_recording/README.md),
  [`devices`](../modules/api/devices/README.md),
  [`shared_queue`](../modules/api/shared_queue/README.md),
  [`events`](../modules/api/events/README.md),
  [`shared_graphs`](../modules/api/shared_graphs/README.md),
  [`access_modes`](../modules/api/access_modes/README.md),
  [`buffer_requests`](../modules/api/buffer_requests/README.md),
  [`shared_buffer`](../modules/api/shared_buffer/README.md),
  [`buffers`](../modules/api/buffers/README.md),
  [`accessors`](../modules/api/accessors/README.md),
  [`span`](../modules/api/span/README.md),
  [`reduction`](../modules/api/reduction/README.md),
  [`kernel_bundles`](../modules/api/kernel_bundles/README.md),
  [`queues`](../modules/api/queues/README.md),
  [`usm_allocation`](../modules/api/usm_allocation/README.md)
- extension: [`property_lists`](../modules/extension/property_lists/README.md),
  [`matrix`](../modules/extension/matrix/README.md),
  [`kernel_properties`](../modules/extension/kernel_properties/README.md),
  [`enqueue_functions`](../modules/extension/enqueue_functions/README.md),
  [`architectures`](../modules/extension/architectures/README.md),
  [`intel_descriptors`](../modules/extension/intel_descriptors/README.md),
  [`forward_progress`](../modules/extension/forward_progress/README.md),
  [`peer_memory`](../modules/extension/peer_memory/README.md),
  [`imported_resources`](../modules/extension/imported_resources/README.md),
  [`oneapi_graph`](../modules/extension/oneapi_graph/README.md)
- umbrella: [`spec_headers`](../modules/umbrella/spec_headers/README.md)
- The program [`sushisycl++`](../applications/sushisycl_cxx/README.md)
- The [benchmarks](../applications/benchmarks/README.md) that `sy bench <name>` runs
