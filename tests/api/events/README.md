# tests/api/events

- `test_event.cpp`: waiting, the state of a command, equality, and an event that outlives its queue.
- `test_ended_event_number.cpp`: the library never gives a number twice.
- `test_dependency_list.cpp`: the references a list of events becomes.
- `test_queue_share.cpp`: a queue ends with its last share.
- `test_shared_queue_access.cpp`, `test_command_times_access.cpp`: the exported functions.
- `test_times_share.cpp`: the times of a command stay while somebody has a share.
- `compile_profiling_queries.cpp`: the time each question returns.

| Helper | Holds |
| --- | --- |
| `counted_queue.hpp` | A queue of the library that counts its ends, timed when a test asks for it |

The tests include headers of `modules/api/queues/`, since only a queue makes events.
