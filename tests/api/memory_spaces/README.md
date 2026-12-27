# tests/api/memory_spaces

- `test_local_accessor.cpp`: accessors of 0 to 3 dimensions share the memory of a group and do not
  overlap, and one converts to an accessor that only reads.
- `test_group_local_memory.cpp`: a group shares an object, with and without arguments.
- `compile_multi_ptr.cpp`: conversions between memories and the operators of a pointer.
- `compile_multi_ptr_declaration.cpp`: a pointer that names no decoration is a `legacy` one.
- `compile_decorated.cpp`: the names of the decorations.
- `compile_local_memory_plan.cpp`: where pieces of local memory start, and what they add up to.
- `compile_element_slice.cpp`: one index at a time reaches the element three indices reach.
