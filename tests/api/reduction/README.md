# tests/api/reduction

- `test_partial_value.cpp`: a partial value with an identity and one without, merged and finished.
- `test_reduction_term.cpp`: the operators of a reducer, its identity, and the order of a merge.
- `test_array_partial.cpp`, `test_array_reduction_term.cpp`: a partial value per variable, the
  variable an index names, the order of a merge, and an array without variables.
- `test_group_partial.cpp`: a group of 12 work-items brings 3 variables together at once and 77 in
  parts, each beside a variable of another reduction.
- `test_term_pack.cpp`: three reductions get their own reducers, in order.
- `test_reduction.cpp`, `test_span_reduction.cpp`: the property, an identity of the program, and
  that a span has to say its extent.
- `test_starts_from_identity.cpp`: the refusal to start from an identity nobody knows.
- `test_buffer_reduction.cpp`: what a reduction over a buffer asks of it.
- `test_group_total.cpp`: the last of 40 groups writes the variable, and none before it.
- `test_reduction_kernels.cpp`: the work-items of one group of an `nd_range`, an empty range,
  and what the kernel asks for.
- `test_launch_reductions.cpp`: one launch visits each place once, in as many groups as the device
  wants; an empty range finishes too. It is a kernel source, compiled in C++17 and in C++26.
- `compile_range_slice.cpp`: groups of 1, 4 and 16 visit each place of a range once, in one to three
  dimensions.
- `compile_identity_source.cpp`, `compile_reducer.cpp`, `compile_array_reducer.cpp`,
  `compile_reduction_arguments.cpp`, `compile_reduction_properties.cpp`: the identities, the member
  types and the traits.

| Helper | Holds |
| --- | --- |
| `largest_place.hpp` | A value and an operator whose identity nobody knows |
