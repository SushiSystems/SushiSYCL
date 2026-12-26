# plugin_loader

An internal module: it finds and loads the plugins that hold the backends.

- `SushiSYCL/plugin_loader/backend_source.hpp`: `BackendSource`, where the runtime takes its backends
  from. A test gives the runtime one of its own.
- `SushiSYCL/plugin_loader/plugin_folder.hpp`: `PluginFolder`, the source that loads every
  `sushisycl_backend_*` library of one folder, in the order of the file names.
- `SushiSYCL/plugin_loader/plugin_report.hpp`: `PluginReport`, who hears what became of each plugin.
  The runtime logs it, and `sushisycl++`, which loads no SushiLog, prints it.

A plugin stays loaded until the process ends, also when its backend is gone: a driver or SushiLog,
which the plugin brings with it, may hold memory and threads until then.

A plugin that cannot be used is left out, and the report gets one line that says why: the file does
not load, it lacks the entry point, it is built for another ABI version, or it gives no backend. The
line about another version names the file and both versions. A folder that cannot be read is one line
and no backend.

The module depends on `backend_interface` and `dynamic_library`.

The tests are in `tests/runtime/plugin_loader/`.
