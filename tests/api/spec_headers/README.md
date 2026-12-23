# tests/api/spec_headers

- `test_sycl.cpp`: programs that include `<sycl/sycl.hpp>` alone and run on the default device: a
  vector sum in device memory, a transpose block by block in local memory, a matrix product in
  shared memory, a histogram counted with atomics and scanned by a group, a dot product by
  reduction, a loop whose steps a host task checks, and a matrix product in buffers. `sushisycl++`
  compiles them in C++17 and in C++26, and they link the built `sushisycl` library as a user's
  program does.
