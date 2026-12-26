# device_info

An internal module: the questions the runtime asks a device, and the form in which a plugin answers.

- `SushiSYCL/device_info/device_query.hpp`: `DeviceQuery<Value>`, a key with a name and the type of
  its answer, and `DeviceValue`, the variant that crosses the plugin's boundary.
- `SushiSYCL/device_info/device_facts.hpp`: `DeviceFacts`, the table a backend fills when it finds a
  device.
- `SushiSYCL/device_info/float_features.hpp`: `FloatFeature`, what a type keeps of IEEE 754, with
  the keys that ask for it.
- `SushiSYCL/device_info/core_queries.hpp`, `vector_queries.hpp`, `core_aspects.hpp` and
  `device_kind.hpp`: the keys of SYCL 2020's own queries and aspects that a device answers.

Keys are compared by name, because each binary of the process has its own copy of a key. An
enumeration crosses as a 64-bit number. A module that adds a query declares its key itself, and a
device that does not know the key gives no answer.

The module depends on the standard library alone.

The tests are in `tests/runtime/device_info/`.
