# tests/api/memory_spaces

- `test_local_accessor.cpp`: accessors of 0 to 3 dimensions share the memory of a group and do not
  overlap. The program has a command group of its own, which adds up the bytes.
- `test_group_local_memory.cpp`: a group shares an object, with and without arguments.
- `compile_multi_ptr.cpp`: conversions between memories and the operators of a pointer.
- `compile_address_space.cpp`, `compile_local_memory_request.cpp`: the names of the memories and the
  request an accessor makes.
- `compile_element_slice.cpp`: one index at a time reaches the element three indices reach.
