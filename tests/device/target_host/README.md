# tests/device/target_host

- `test_range_chunk.cpp`: every part of a 2 × 3 × 4 range visits what three nested loops visit, in the
  same order, and an item past 2^32 keeps its indices.
- `compile_host_kernel.cpp`: the structs a plugin reads are plain.
