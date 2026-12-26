# events

`sycl::event`, the name of a command.

| Header | Holds |
| --- | --- |
| `event.hpp` | `sycl::event` |
| `profiling_queries.hpp` | `info::event_profiling`, the questions about when a command ran |
| `dependency_list.hpp` | `DependencyList`, the events a command waits for, as the library reads them |
| `queue_share.hpp` | `QueueShare`, one share in a queue of the library, and `report_failures` |
| `times_share.hpp` | `TimesShare`, one share in the times of a command |
| `shared_queue_access.hpp` | The exported functions that share a queue and wait for its commands |
| `ended_event_number.hpp` | The exported function that numbers the events without a command |
| `command_times_access.hpp` | The exported functions that share and read the times of a command |

An event is a share of its queue and a number, so making one records nothing on the device. It
outlives the `sycl::queue` it came from. An event without a command has ended. The library numbers
these as well, so two of them are equal only when one is a copy of the other.

`wait()` blocks the calling thread, and throws `errc::invalid` in a host task the command is behind.
`wait_and_throw()` also hands the failures of the queue to the program's handler.

`get_profiling_info` waits for the command and answers in nanoseconds of the host's steady clock:
when the queue got the command, when the commands before it had ended and when it had ended itself.
The event holds a share of these times, so they outlive the queue. It throws `errc::invalid` for an
event of a queue without `property::queue::enable_profiling`, and `errc::profiling` for a host task
that never ran.

The wait list of the specification is not declared yet.

The module depends on `devices`, `event_tickets`, `exceptions`, `status` and `version`, and its source
on `library_boundary` and `shared_queue`.
