# tests/runtime/submission

- `test_in_order_queue/test_commands.cpp`: the order of the commands, what a failure skips, what
  `finish()` returns and how far the queue says it has come.
- `test_in_order_queue/test_after.cpp`: a queue behind the mark of another one: who waits, and which
  failures it takes over.
- `test_mark.cpp`: what a mark answers, when its marker is recorded again, and that it keeps its
  queue.
- `test_failure_cell.cpp`: the first failure and the commands it touches.
- `test_stream_commands.cpp`: each command reaches the stream with its own values.
- `compile_command.cpp`: what counts as a command.

| Helper | Holds |
| --- | --- |
| `recording_context.hpp` | A context whose streams write down what they are given and answer as the test says |
