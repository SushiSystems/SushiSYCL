# event_tickets

What a program and the library tell each other about queues and their commands.

| Header | Holds |
| --- | --- |
| `event_reference.hpp` | `EventTicket`, a command's number in its queue; `EventReference`, a ticket with its queue; `Dependencies`, an array of references and, inside the library, a list of marks |
| `recorded_ticket.hpp` | `recorded_ticket()`, the name of a command a graph has in place of the device, and the questions to such a name |
| `command_period.hpp` | `CommandPeriod`, when a command was given, began and ended |
| `share.hpp` | `Share`, which keeps an object of the library alive |
| `queue_callbacks.hpp` | `QueueCallbacks`, the object a program hangs on a queue and the functions that destroy it, report to it and keep an exception in it |

The structs have standard layout and no member of the standard library, since a Debug program on
Windows lays out `std::vector` and `std::function` differently from the library. Each side frees
what it allocated: the library calls `QueueCallbacks::destroy` and never frees the object itself.

The module depends on `status`.
