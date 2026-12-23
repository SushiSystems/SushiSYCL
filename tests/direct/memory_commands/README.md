# tests/direct/memory_commands

- `test_fill/test_elements.cpp`: values of one, two and four bytes, in a source without `-fsycl`.
- `test_fill/test_kernels.cpp`: larger values, which a kernel writes; compiled in C++17 and in C++26.
