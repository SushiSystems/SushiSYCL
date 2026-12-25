# tests/api/vector_types

A vector is computed with by the compiler as well as by a program, so most checks run there.

- `test_vec.cpp`: how a `vec` is laid out and made, and how it reads and writes through a
  `multi_ptr`.
- `test_convert_number.cpp`: a number is rounded in each direction on its way to an integer, to a
  smaller floating-point type and from an integer no `float` holds.
- `compile_marray.cpp`, `compile_vec_aliases.cpp`, `compile_marray_aliases.cpp`: math arrays and the
  short names of both.
- `compile_element_operators.cpp`: every operator at every place, between vectors, views, math
  arrays and one value, and the pairs that have none.
- `compile_swizzle.cpp`, `compile_vector_views.cpp`: which elements a view shows, which views can be
  written to, and an assignment between two views of one vector.
- `compile_simple_swizzles.cpp`: the views named by letters. It defines `SYCL_SIMPLE_SWIZZLES`, so it
  is never joined with another source.
- `compile_vector_members.cpp`, `compile_vector_features.cpp`, `compile_element_names.cpp`,
  `compile_elem.cpp`, `compile_element_load.cpp`, `compile_single_element.cpp`: the members of a
  vector.
- `compile_element_traits.cpp`, `compile_each_element.cpp`, `compile_group_parts.cpp`: what the
  headers are built from.
- `compile_half.cpp`, `compile_bit_cast.cpp`, `compile_byte.cpp`, `compile_rounding_mode.cpp`: the
  smaller types, and that a `half` brings no function of the library into a program's call. The arithmetic of `half` is tested in `tests/device/device_math/`.
