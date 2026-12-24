# graph_recording

An internal module: what a command waits for when a graph gets it in place of the device.

| Header | Holds |
| --- | --- |
| `open_graph.hpp` | `OpenGraph`, a graph that still gets nodes, its lock and its number |
| `queue_recorder.hpp` | `QueueRecorder`, which adds the commands of one queue, and `RecordedOrder` |

A `QueueRecorder` adds each submission behind the nodes its dependencies name. In the order `Chain`
it also waits for the node before, in `Free` for the last barrier, and in `Explicit` for nothing
else. `block()` adds an empty node that later commands of the queue wait for; behind everything, it
waits for the nodes nobody waits for yet.

The name of a recorded command is an `EventTicket` with the graph's number and the node's
(`modules/api/event_tickets/`, `recorded_ticket.hpp`). A dependency on any other command is refused
with `Status::GraphMisuse` and one `ERROR` line. A submission that fails leaves no node behind.

The module depends on `event_tickets`, `graph` and `status`, and its sources on `logging`.

The tests are in `tests/api/graph_recording/`.
