# tests/device/target_contract

- `compile_is_target_intrinsics.cpp`: a type with every primitive passes, and one without local
  memory or without atomic operations does not.
- `compile_work_item_place.cpp`: a place is plain bytes.
- `compile_group_scope.cpp`, `compile_memory_order.cpp`: the numbers of the groups and the order of
  the scopes.
- `compile_memory_space.cpp`, `compile_atomic_access.cpp`: the memories, and what an atomic operation
  is told.
- `compile_local_alignment.cpp`: local memory is aligned for the largest vector type of SYCL.
