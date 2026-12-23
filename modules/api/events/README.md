# events

`sycl::event`, the name of a command.

| Header | Holds |
| --- | --- |
| `event.hpp` | `sycl::event` |
| `dependency_list.hpp` | `DependencyList`, the events a command waits for, as the library reads them |
| `queue_share.hpp` | `QueueShare`, one share in a queue of the library, and `report_failures` |
| `shared_queue_access.hpp` | The exported functions that share a queue and wait for its commands |

An event is a share of its queue and a number, so making one records nothing on the device. It
outlives the `sycl::queue` it came from. An event without a command has ended.

`wait()` blocks the calling thread, and throws `errc::invalid` in a host task the command is behind.
`wait_and_throw()` also hands the failures of the queue to the program's handler.

The wait list and the profiling questions of the specification are not declared yet.

The module depends on `devices`, `event_tickets`, `exceptions`, `status` and `version`, and its source
on `library_boundary` and `shared_queue`.
