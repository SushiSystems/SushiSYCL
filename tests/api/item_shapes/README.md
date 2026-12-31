# tests/api/item_shapes

Every check of this folder runs in the compiler.

- `compile_item_shape.cpp`, `compile_nd_item_shape.cpp`, `compile_single_task_shape.cpp`: the sizes
  of each shape and what it gives a kernel, with the size of a group a kernel fixes.
- `compile_work_size_of.cpp`, `compile_range_of.cpp`: a range of one or two dimensions fills the last
  entries of a size, and is read back from them.
