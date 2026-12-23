# tests/api/math

The functions themselves are tested in `tests/device/device_math/`. Here each name reaches its own
function, for `float`, `double`, `half`, a `vec`, a `marray` and a view.

- `test_math_functions.cpp`: 53 functions against the standard library, and those that take an
  integer, one number beside several or a pointer.
- `test_fast_functions.cpp`: the functions of `sycl::native`.
- `test_integer_functions.cpp`, `test_common_functions.cpp`: for one number and for several.
- `test_geometric_functions.cpp`, `test_vector_length.cpp`: lengths, also of vectors whose squares
  are too large or too small for their type.
- `test_relational_functions.cpp`: the comparisons with a NaN, `any`, `all`, `select` and
  `bitselect`, and what each returns for a vector and for a math array.
- `compile_operand_values.cpp`, `compile_apply_to_operands.cpp`: which operands go together.
