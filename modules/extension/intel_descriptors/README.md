# intel_descriptors

The device descriptors of `sycl_ext_intel_device_info` in `sycl::ext::intel::info::device`. The
macro `SYCL_EXT_INTEL_DEVICE_INFO` is 6, the version that added the clock and the bus of the memory.

| Header | Descriptors |
| --- | --- |
| `identity_descriptors.hpp` | `pci_address`, `uuid`, `device_id` |
| `memory_descriptors.hpp` | `free_memory`, `max_mem_bandwidth`, `memory_clock_rate`, `memory_bus_width` |
| `unit_descriptors.hpp` | `gpu_eu_simd_width`, `gpu_eu_count`, `gpu_slices`, `gpu_subslices_per_slice`, `gpu_eu_count_per_subslice`, `gpu_hw_threads_per_eu` |
| `optional_answer.hpp` | What they share |
| `intel_descriptors.hpp` | All of them, and the macro |

Each has an aspect in `api/devices`, and a device without the aspect throws
`errc::feature_not_supported`. `runtime/intel_device_info` lists which backend answers which. No
backend answers `max_mem_bandwidth`. The older names `info::device::ext_intel_*`, which the
specification calls deprecated, are left out.

The tests are in `tests/extension/intel_descriptors/`.
