# tests/runtime/plugin_loader

- `test_plugin_folder.cpp`: plugins load in the order of their file names, and each kind of broken one
  is left out with one line that names it. The build puts one small plugin per case into a folder of
  its own; the test writes the file that is no library.
- `test_loaded_backend.cpp`: the owner keeps its backend when it moves.
- `compile_backend_source.cpp`, `compile_plugin_report.cpp`: the source and the report are
  interfaces.

| Helper | Holds |
| --- | --- |
| `named_backend.hpp` | A backend with a name and no platform |
| `usable_plugin.cpp`, `outdated_plugin.cpp`, `silent_plugin.cpp`, `empty_plugin.cpp` | The plugins: a good one, one of another ABI version, one without an entry point, one without a backend |
