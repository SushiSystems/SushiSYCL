# plugin_loader

An internal module: it finds and loads the plugins that hold the backends.

- `SushiSYCL/plugin_loader/backend_source.hpp`: `BackendSource`, where the runtime takes its backends
  from. A test gives the runtime one of its own.
- `SushiSYCL/plugin_loader/plugin_folder.hpp`: `PluginFolder`, the source that loads every
  `sushisycl_backend_*` library of one folder, in the order of the file names.
- `SushiSYCL/plugin_loader/loaded_backend.hpp`: `LoadedBackend`, a backend with the library its code
  is in. The library stays loaded until the backend is gone.

A plugin that cannot be used is left out, and one `WARN` line says why: the file does not load, it
lacks the entry point, it is built for another ABI version, or it gives no backend. The line about
another version names the file and both versions. A folder that cannot be read is one `WARN` line and
no backend. Each plugin that loads is one `INFO` line.

The module depends on `backend_interface`, `dynamic_library` and `logging`.

The tests are in `tests/runtime/plugin_loader/`.
