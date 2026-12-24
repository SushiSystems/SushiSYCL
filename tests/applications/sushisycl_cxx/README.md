# tests/applications/sushisycl_cxx

- `test_compile_program.cpp`: the program lists its four targets, prints one line for a
  refusal and for a front end that does not start, and exits with 1.
- `device_headers/compile_wchar.cpp`: the device passes of the three GPU targets read no vector
  intrinsics for the standard headers, and all of them for a source that includes `<immintrin.h>`.
  It checks nothing when the host is no x86-64.
