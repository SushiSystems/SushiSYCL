# tests/compiler/host_target

- `test_host_target/test_table_entry.cpp`: the name the target answers to.
- `test_host_target/test_kernels.cpp`: a kernel compiled through `sushisycl++` runs with its captures,
  in C++17 and in C++26. The build runs the program, its launcher form and the front end on
  `host_kernel.cpp`, so these cases are in the program only when a front end was found
  (`docs/getting_started/BUILD_AND_TEST.md`).

| Helper | Holds |
| --- | --- |
| `host_kernel.hpp` | One kernel launch per language mode, with an entry point and a launch function of its own until `direct/kernel_entry` holds them |
