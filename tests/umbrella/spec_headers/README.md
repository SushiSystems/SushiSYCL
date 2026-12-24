# tests/umbrella/spec_headers

- `test_sycl/test_programs.cpp`: programs that include `<sycl/sycl.hpp>` alone and run on the
  default device: a vector sum in device memory, a transpose block by block in local memory, a
  matrix product in shared memory, a histogram counted with atomics and scanned by a group, a dot
  product by reduction, a loop whose steps a host task checks, a matrix product in buffers, vectors
  turned to length 1, a sum of numbers of 16 bits, and a tuple a kernel carries. `sushisycl++`
  compiles them in C++17 and in C++26, and they link the built `sushisycl` library as a user's
  program does.
- `test_sycl/test_math.cpp`: every math function in a kernel, for `float` and `double`, against the
  library of the host.
- `compile_sycl.cpp`: `<sycl/sycl.hpp>` alone defines the macro of every extension, so a program can
  ask before it includes the extension's header.
- `ext/oneapi/`: the paths of the oneAPI extensions declare their names, one source for each.
