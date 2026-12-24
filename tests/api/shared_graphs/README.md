# tests/api/shared_graphs

Every test of this folder runs over `modules/runtime/recording_backend/`, which says when a launch
has ended.

- `test_shared_graph.cpp`: which queues a graph records, which it refuses, and when a recording ends.
- `test_shared_executable.cpp`: a launch starts behind the one before, which updates are refused, and
  what stays until the launches have ended.
- `test_launched_graph.cpp`: when a graph and the memory its kernels borrow end, and which updates
  need a new object or break the old one.

| Helper | Holds |
| --- | --- |
| `recorded_device.hpp` | A device over a recording with queues, and two graphs for it |
