# intel_device_info

The questions behind `sycl_ext_intel_device_info` that a backend answers. The module depends on
`device_info`.

- `intel_device_queries.hpp`: the place on the PCI bus, the PCI number of the model, the UUID, the
  free memory, the clock and the bus of the memory, and the counts of slices, subslices and
  execution units of an Intel GPU.
- `intel_aspects.hpp`: one aspect for each question, which a backend sets beside its answer. A
  device without an answer lacks the aspect.

| Backend | Answers |
| --- | --- |
| `cuda`, `hip` | The PCI address, the UUID, the free memory, and the clock and the bus of the memory |
| `level_zero` | The PCI address, the PCI number, the UUID, the clock and the bus of the memory, and the counts |
| `host` | None |

No backend knows the bandwidth of its memory, so the extension's `max_mem_bandwidth` has no key
here.

The tests are in `tests/runtime/intel_device_info/`.
