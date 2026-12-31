# tests/backend/work_group_runner

- `test_work_group_runner/test_barriers.cpp`: work-items run once with their places, wait for their
  group or their sub-group, and keep their stacks. A barrier one of them never reaches ends the
  program; that test is medium, since it starts a process.
- `test_work_group_runner/test_exchanges.cpp`: reductions and scans combine from left to right,
  a selection gets another work-item's value, or the own one when there is no such work-item, and
  exchanges of different sizes stay apart.
- `test_work_group_runner/test_memory.cpp`: a group shares its dynamic memory, and every call for
  static memory gets bytes of its own.
- `test_work_group_runner/test_refusals.cpp`: an operation the host cannot do ends the program with
  its name; that test is medium too.
- `test_local_memory.cpp`: blocks grow, pieces are aligned and apart, and the next group gets the
  same bytes.

`benchmark_work_group_runner.cpp` measures what a work-item costs without a barrier and what each
barrier adds, on one thread, for groups of 64, 256 and 1,024. It runs with `sy bench` after `sy
build --benchmarks --type release`.

| Helper | Holds |
| --- | --- |
| `group_runs.hpp` | Runs a callable over work-groups on the calling thread |
