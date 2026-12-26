# tests/applications/sushisycl_cxx

- `test_compile_program.cpp`: the program lists its four targets and the two words, prints one line for
  a refusal and for a front end that does not start, and exits with 1. It prints what `any-machine`
  stands for, and asks the plugins of the tree for `this-machine`, which is the CPU alone without one.
- `test_backend_devices.cpp`: the devices of every platform are listed, over a backend of the test's
  own.
- `test_printed_plugin_report.cpp`: a plugin that is left out is one note.
- `device_headers/compile_wchar.cpp`: the device passes of the three GPU targets read no vector
  intrinsics for the standard headers, and all of them for a source that includes `<immintrin.h>`.
  It checks nothing when the host is no x86-64.
