# tests/device/target_host

- `test_range_chunk.cpp`: every part of a 2 × 3 × 4 range visits what three nested loops visit, in
  the same order, and an item past 2^32 keeps its indices.
- `test_group_items.cpp`: the work-items of a 2 × 3 × 4 group are visited in order, and the visit
  ends after one that leaves others waiting.
- `test_host_target.cpp`: the place in a full sub-group and in a last one of 6. Barriers and
  exchanges need a backend; `tests/backend/work_group_runner/` tests them.
- `test_host_atomics.cpp`: four threads lose no sum and no extreme, and a pointer moves by bytes.
- `compile_native_order.cpp`: the compiler's number for each order.
- `compile_current_target.cpp`, `compile_group_context.cpp`: the host is the target of a pass that
  takes its header, and a new context has no started work-item.
- `compile_host_kernel.cpp`: the structs a plugin reads are plain.
