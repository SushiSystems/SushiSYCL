# runtime_root

An internal module: the object that composes the backends, and the one instance the process has.

- `SushiSYCL/runtime_root/runtime.hpp`: `Runtime`, the list of platforms and devices over a
  `BackendSource` and a device filter. Building it loads nothing. The first call that asks for a
  device loads the backends, and the list stays the same from then on. `kernels()` returns the
  `KernelRegistry` every device shares, and `host_tasks()` the `HostTasks` every queue shares, with
  at most four times the hardware threads.
- `SushiSYCL/runtime_root/runtime_device.hpp`: `RuntimeDevice`, a device with its place in the list.
  `context()` opens the device at its first call; after a refusal the next call tries again.
  `create_queue()` creates an `InOrderQueue` of the device, and `memory()` returns its `UsmHeap`.
- `SushiSYCL/runtime_root/process_runtime.hpp`: `process_runtime()`, the instance of the process.
- `SushiSYCL/runtime_root/logged_plugin_report.hpp`: `LoggedPluginReport`, which writes what became of
  each plugin to the log.

`process_runtime()` looks for plugins in the folder of the library it is linked into, reads
`SY_DEVICE_FILTER`, and keeps that library loaded. It is never destroyed, because the threads and the
drivers it uses may already be gone when the process ends. Only the entry points of the public
interface call it. Every class below takes what it needs through its constructor, so a test builds a
`Runtime` over a backend of its own.

Each plugin that loads is one `INFO` line, and each one that is left out one `WARN` line with the
reason. Each device it lists is one `INFO` line. A list without a device is one `WARN` line. A
device that does not say what kind it is, and a context that does not open, are one `ERROR` line
each.

The module depends on `backend_interface`, `plugin_loader`, `device_selection`, `device_info`,
`host_tasks`, `kernel_registry`, `submission`, `usm`, `dynamic_library`, `status` and `logging`.

The tests are in `tests/runtime/runtime_root/`.
