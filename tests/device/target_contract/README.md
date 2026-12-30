# tests/device/target_contract

- `compile_is_target_intrinsics.cpp`: a type with every primitive passes, and one without local
  memory, atomic operations, math or a refusal does not.
- `compile_has_launch_place.cpp`: a target that starts kernels says where a work-item is and how
  large a kernel object may be.
- `compile_takes_fixed_sizes.cpp`: a target takes the size of a work-group and of a sub-group.
- `compile_has_half_products.cpp`: a target multiplies fragments of matrices when it has every
  operation of them; `compile_matrix_order.cpp` checks the orders of a matrix.
- `compile_has_math.cpp`: the math of a target is asked for `float`, `double` and 16-bit numbers.
  `math_primitives.hpp` declares the types both files ask about.
- `compile_work_item_place.cpp`: a place is plain bytes.
- `compile_group_scope.cpp`, `compile_memory_order.cpp`: the numbers of the groups and the order of
  the scopes.
- `compile_memory_space.cpp`, `compile_atomic_access.cpp`: the memories, and what an atomic
  operation is told.
- `compile_architecture_number.cpp`: newer versions of a family have larger numbers, and a target
  that states no architecture has 0.
- `compile_local_alignment.cpp`: local memory is aligned for the largest vector type of SYCL.
- `compile_gpu_range_group.cpp`: a group of a plain range holds whole sub-groups, and a range smaller
  than a group runs in one of its own size.
