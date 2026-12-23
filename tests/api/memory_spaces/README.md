# tests/api/memory_spaces

- `test_local_accessor.cpp`: accessors of 0 to 3 dimensions share the memory of a group and do not
  overlap.
- `test_group_local_memory.cpp`: a group shares an object, with and without arguments.
- `compile_multi_ptr.cpp`: conversions between memories and the operators of a pointer.
- `compile_address_space.cpp`: the names of the memories.
- `compile_local_memory_plan.cpp`: where pieces of local memory start, and what they add up to.
- `compile_element_slice.cpp`: one index at a time reaches the element three indices reach.
