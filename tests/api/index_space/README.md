# tests/api/index_space

The `compile_*.cpp` files run in the compiler.

- `compile_range.cpp`, `compile_id.cpp`, `compile_item.cpp`: values and conversions of the three
  types.
- `compile_nd_range.cpp`, `compile_nd_item.cpp`, `compile_group.cpp`: the numbers of a work-item in
  a launch of 4 × 6 × 8 in groups of 2 × 3 × 4.
- `compile_linear_index.cpp`: the number of a place.
- `test_group_copy.cpp`: a group fetches every third element of an array, and all of it has arrived
  after the wait.
- `compile_device_event.cpp`: the end of a copy holds nothing.
- `test_sub_group.cpp`: a sub-group knows its numbers in a running group, and a function without the
  item reaches it.
- `compile_uniform_range.cpp`, `compile_contiguous_block.cpp`: ranges with equal dimensions, and
  blocks with and without gaps.
- `compile_index_vector.cpp`: the operators `range` and `id` share.
