# tests/extension/architectures

- `compile_architecture.cpp`, `compile_vendor_versions.cpp`: newer architectures of a family are
  larger, and two names of one architecture are equal.
- `compile_listed_architecture.cpp`: a number outside the list is `unknown`.
- `compile_arch_category.cpp`: which architectures a category holds.
- `compile_architecture_conditions.cpp`: the conditions in a pass for the host and, while the tests
  are built, in the passes for an NVIDIA, an AMD and an Intel GPU.
- `test_if_architecture/test_conditions.cpp`: the first condition that holds decides which function
  runs.
- `test_if_architecture/test_kernels.cpp`: a kernel runs the function of the architecture its device
  names, on the host and on the GPUs of `SY_GPU_TARGETS`.
- `test_architecture_descriptor.cpp`: the host answers with its instruction set.
