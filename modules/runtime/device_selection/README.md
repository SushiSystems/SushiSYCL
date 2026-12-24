# device_selection

An internal module: which devices a program sees, and which of them it gets when it names none.

- `SushiSYCL/device_selection/device_filter.hpp`: `DeviceFilter::parse()` reads the value of
  `SY_DEVICE_FILTER`. The runtime root reads the variable itself.
- `SushiSYCL/device_selection/default_device.hpp`: `default_device()` prefers a GPU, then an
  accelerator, then the CPU, and takes the first of two equals.

A filter is a list with commas. `cuda` admits every device of that backend, and `cuda:1` admits its
second one. The runtime root does not ask a backend that no entry names for its devices. An empty
filter admits every device. An entry that cannot be read is left out with one
`WARN` line, so a filter that holds nothing else admits no device.

The module depends on `device_info` and `logging`.

The tests are in `tests/runtime/device_selection/`.
