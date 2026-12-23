# tests/direct/work_groups

Each test runs one work-group on the calling thread with the host backend's `WorkGroupRunner`,
through `tests/one_group.hpp`.

- `test_group_kinds.cpp`: a full sub-group and a last one of 8 know their numbers.
- `test_barrier.cpp`: a barrier holds the work-group, or the sub-group alone.
- `test_group_algorithms.cpp`: reductions, scans, selections and the two questions over a group of
  40.
- `test_local_memory.cpp`: the group shares an object, and a second call gives another.
