# tests/runtime/runtime_root

- `test_runtime.cpp`: when the backends load, the order and the numbers of the devices, what a filter
  leaves, and the default device.
- `test_runtime_device.cpp`: a context is opened once, and again after a refusal; the device has one
  memory, and says why it gives no queue.
- `test_logged_plugin_report.cpp`: a plugin that is left out is one `WARN` line with its reason.
- `test_process_runtime.cpp`: every thread gets the same runtime, which runs host tasks. No plugin
  lies beside this program, so it finds no device.

| Helper | Holds |
| --- | --- |
| `fake_backend.hpp` | A backend with the devices a test gives it, and the source that counts its loads |
