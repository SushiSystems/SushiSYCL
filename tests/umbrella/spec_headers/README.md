# tests/umbrella/spec_headers

- `test_sycl/test_programs.cpp`: programs that include `<sycl/sycl.hpp>` alone and run on the
  default device: a vector sum in device memory, a transpose block by block in local memory, a
  matrix product in shared memory, a histogram counted with atomics and scanned by a group, a dot
  product by reduction, a loop whose steps a host task checks, a matrix product in buffers, vectors
  turned to length 1, a sum of numbers of 16 bits, and a tuple a kernel carries. `sushisycl++`
  compiles them in C++17 and in C++26, and they link the built `sushisycl` library as a user's
  program does.
- `test_sycl/test_complex_functions.cpp`: a kernel gets from each function of one complex number in
  `device_math`, and from `ComplexPow`, what the host's library returns. `std::complex` reaches them
  only on Linux, so this test runs them on Windows too.
- `test_sycl/test_groups.cpp`: a barrier, a reduction and two questions in a group whose last
  sub-group is not full, and a group that takes all the local memory its device tells.
- `test_sycl/test_math.cpp`: every math function in a kernel, for `float` and `double`, against the
  library of the host.
- `test_sycl/test_library_math.cpp`: a kernel calls the functions of `<cmath>` for `float` and
  `double` and gets what the host's library returns.
- `test_sycl/test_library_complex.cpp`: a kernel computes with `std::complex` of `float` and `double`
  and gets what the host's library returns. It also multiplies and divides as GCC's library asks
  clang for it, on Windows too, once with an infinite operand.
- `compile_sycl.cpp`: `<sycl/sycl.hpp>` alone defines the macro of every extension, so a program can
  ask before it includes the extension's header.
- `ext/oneapi/`: the paths of the oneAPI extensions declare their names, one source for each.
- `ext/oneapi/test_bindless_images/`: Vulkan and a queue share one GPU. `test_memory.cpp` writes a
  buffer on one side and reads it on the other, for a plain and for a dedicated allocation, and maps
  a part of one. `test_semaphores.cpp` signals once and makes no later call, hands a buffer over
  1,000 times without a host wait, and does one turn with binary semaphores. The tests are `Large_`
  and need a GPU that both interfaces see; without one, or without Vulkan 1.2, they are skipped.

The other files of that folder are the Vulkan side. They declare what they call in
`vulkan_declarations.hpp` and load the library at run time, so no Vulkan package is needed:

```
sy test --label large --filter '*Large_Vulkan*'
```
