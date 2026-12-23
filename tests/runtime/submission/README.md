# tests/runtime/submission

- `test_in_order_queue/test_commands.cpp`: the order of the commands, what a failure skips, what
  `finish()` returns and how far the queue says it has come.
- `test_in_order_queue/test_after.cpp`: a queue behind the mark of another one: who waits, which
  failures it takes over, and what `settle()` finds without waiting.
- `test_in_order_queue/test_held.cpp`: a queue behind a point the host has yet to reach: the order
  of its commands and marks, what a failure skips, and what may pass.
- `test_in_order_queue/test_held_threads.cpp`: one thread gives commands while another reaches the
  points, 500 times.
- `test_host_point.cpp`: when a point is reached, its failure, and who goes on then.
- `test_owed_point.cpp`: which waits a thread refuses because it owes the point they need.
- `test_held_commands.cpp`: the order of commands behind several points, and that nothing is held for
  whoever has waited for the last one.
- `test_held_launch.cpp`: a launch keeps its kernel object, with its alignment.
- `test_mark.cpp`: what a mark answers, also after its queue is gone, and when its marker is recorded
  again.
- `test_failure_cell.cpp`: the first failure and the commands it touches.
- `test_stream_commands.cpp`: each command reaches the stream with its own values.
- `compile_command.cpp`: what counts as a command, and which ones can be given later.
- `compile_issue_waiter.cpp`: a waiter is an interface.

| Helper | Holds |
| --- | --- |
| `recorded_queue.hpp` | A queue over the context of `modules/runtime/recording_backend/`, and a command nobody reads |
| `open_points.hpp` | A point the test reaches itself |
| `needed_set.hpp` | A command that runs after a failure too |
