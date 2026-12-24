# tests/api/shared_queue

Every test of this folder runs over `modules/runtime/recording_backend/`. Only there can a test make
a command fail after it was given; no command of the host backend does.

- `test_shared_queue/test_dependencies.cpp`: the lane of a command and the marks it waits for.
- `test_shared_queue/test_beside.cpp`: a command that keeps out of the order, one behind a mark, and
  the mark of a command's end.
- `test_shared_queue/test_barriers.cpp`: what a barrier waits for, that each lane and each host task
  behind it waits once, and that commands behind a held barrier share the four lanes.
- `test_shared_queue/test_failures.cpp`: who learns of a failure, and how often.
- `test_shared_queue/test_host_tasks.cpp`: what a host task holds back in a queue of each order, in
  which lane, what its failure skips, and that it may not wait for its own queue. A test ends each
  task itself.
- `test_shared_queue/test_end.cpp`: shares, the log line of a failure nobody took, and who owns the
  callbacks.
- `test_shared_queue/test_scratch.cpp`: kernels of one lane share memory, kernels of two do not.
- `test_shared_queue/test_recording.cpp`: who gets the commands of a queue that records, and which
  calls are refused meanwhile.
- `test_queue_lane.cpp`: when a command is marked, a lane that cannot make a marker, the marks
  before a point of the host, and whether a lane is open.
- `test_host_task_marks.cpp`: a host task beside the lanes is found by its number until it has
  ended.
- `test_command_times.cpp`: what the marks, the work of the host, a failed mark and a command that
  never ran say about the times.
- `test_drain_state.cpp`: when commands are done, run on their own or wait for the host.
- `test_kept_queue.cpp`, `test_given_command.cpp`: a share keeps its queue, and a kept command has a
  name.
- `test_retired_objects.cpp`: an object nobody holds ends once the device has done with it, blocks
  nobody, and is left out of a wait while the host holds it.
- `test_requested_launch.cpp`: a backend is told everything a program says about a launch.
- `compile_drainable.cpp`: what retires is destroyed through its interface.
- `compile_empty_command.cpp`: the empty command is a command.
- `compile_mark_list.cpp`: the list of marks is the one dependencies point to.

| Helper | Holds |
| --- | --- |
| `recorded_shared_queue.hpp` | A shared queue over a recording, which counts its ends |
| `blocked_host_task.hpp` | A host task that ends when the test says so |

`tests/api/queues/test_queue/test_threads.cpp` runs the queue from several threads.
