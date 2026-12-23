# tests/direct/launch_shapes

Every check of this folder runs in the compiler.

- `compile_range64.cpp`: the sizes of a range and the index it gives a kernel.
- `compile_index64.cpp`: what an index holds and converts to.
- `compile_place_shape.cpp`: a kernel gets the place of its work-item as it is.
- `compile_single_index.cpp`: only one dimension converts to a number.
