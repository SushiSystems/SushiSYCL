# tests/api/shared_queue

Every test of this folder runs over `modules/runtime/recording_backend/`, on one thread. Only there can
a test make a command fail after it was given; no command of the host backend does.

- `test_shared_queue/test_dependencies.cpp`: the lane of a command and the marks it waits for.
- `test_shared_queue/test_failures.cpp`: who learns of a failure, and how often.
- `test_shared_queue/test_end.cpp`: shares, the log line of a failure nobody took, and who owns the
  callbacks.
- `test_shared_queue/test_scratch.cpp`: kernels of one lane share memory, kernels of two do not.
- `test_queue_lane.cpp`: when a command is marked, and a lane that cannot make a marker.
- `test_retired_queues.cpp`: a queue nobody holds ends after its commands, and blocks nobody.
- `compile_empty_command.cpp`: the empty command is a command.

| Helper | Holds |
| --- | --- |
| `recorded_shared_queue.hpp` | A shared queue over a recording, which counts its ends |

`tests/api/queues/test_queue/test_threads.cpp` runs the queue from several threads.
