# tests/extension/matrix

- `test_matrix_fragment.cpp`: on `ArrayTarget`, whose matrix unit is a loop over 2 by 2 elements, a
  product of two factors of different orders is added to a sum and stored in both orders. The
  expected numbers are worked out by hand. On `PlainTarget`, which has no matrix units, every
  operation is refused by its name.
- `test_joint_matrix_operations.cpp`: on a GPU of `SY_GPU_TARGETS` that lists a product, factors in
  every order give the sums the host computes, in both orders of the sum, and the elements between
  the lines stay as they were. Filled matrices give the sum worked out by hand. The host lists no
  product, so it skips both.
- `test_matrix_combinations.cpp`: the host lists no product.
- `compile_joint_matrix.cpp`, `compile_joint_matrix_operations.cpp` and
  `compile_joint_matrix_prefetch.cpp`: a kernel with matrices compiles for the host and for the GPUs
  of all three vendors.
- `compile_joint_matrix_load_checked.cpp`: Intel's checked load compiles for the host, AMD and
  Intel.
- `compile_use.cpp`, `compile_layout.cpp`, `compile_matrix_type.cpp` and
  `compile_prefetch_hints.cpp`: the enumerations have the specification's numbers, and a hint fits
  into a property list.

`array_target.hpp` holds the two targets, and `matrix_device_test.hpp` the fixture that skips a test
on a device without matrix units.
