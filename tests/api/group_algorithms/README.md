# tests/api/group_algorithms

Each `test_*.cpp` runs one work-group of 40 on the calling thread, so its second sub-group holds 8
work-items.

- `test_group_barrier.cpp`: a barrier holds the work-group or the sub-group.
- `test_group_exchange.cpp`: a broadcast from each kind of source, and shifts, permutes and
  selections with a source inside the group and outside it.
- `test_group_predicates.cpp`: the three questions, with and without a predicate.
- `test_group_reductions.cpp`: a reduction and both scans, with and without a first value.
- `test_joint_predicates.cpp`: the three questions about arrays of 0, 7 and 101 elements.
- `test_joint_reductions.cpp`: a reduction and both scans over 0, 3, 40 and 101 elements, against the
  algorithms of the standard library, and a scan over its own input.
- `compile_joint_slice.cpp`: the slices of a group follow each other and cover the array.
- `compile_function_objects.cpp`, `compile_known_identity.cpp`: each operator and its identity.
- `compile_is_group.cpp`: which types are groups.
