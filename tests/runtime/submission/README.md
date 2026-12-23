# tests/runtime/submission

- `test_in_order_queue/test_commands.cpp`: the order of the commands, what a failure skips, what
  `finish()` returns and how far the queue says it has come.
- `test_in_order_queue/test_after.cpp`: a queue behind the mark of another one: who waits, which
  failures it takes over, and what `settle()` finds without waiting.
- `test_mark.cpp`: what a mark answers, also after its queue is gone, and when its marker is recorded
  again.
- `test_failure_cell.cpp`: the first failure and the commands it touches.
- `test_stream_commands.cpp`: each command reaches the stream with its own values.
- `compile_command.cpp`: what counts as a command.

| Helper | Holds |
| --- | --- |
| `recorded_queue.hpp` | A queue over the context of `modules/runtime/recording_backend/`, and a command nobody reads |
