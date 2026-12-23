# tests/runtime/runtime_root

- `test_runtime.cpp`: when the backends load, the order and the numbers of the devices, what a filter
  leaves, and the default device.
- `test_runtime_device.cpp`: a context is opened once, and again after a refusal.
- `test_process_runtime.cpp`: every thread gets the same runtime. No plugin lies beside this program,
  so it finds no device.

| Helper | Holds |
| --- | --- |
| `fake_backend.hpp` | A backend with the devices a test gives it, and the source that counts its loads |
