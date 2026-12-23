# tests/api/events

- `test_event.cpp`: waiting, the state of a command, equality, and an event that outlives its queue.
- `test_dependency_list.cpp`: the references a list of events becomes.
- `test_queue_share.cpp`: a queue ends with its last share.
- `test_shared_queue_access.cpp`: the exported functions.

| Helper | Holds |
| --- | --- |
| `counted_queue.hpp` | A queue of the library that counts its ends |

The tests include headers of `modules/api/queues/`, since only a queue makes events.
