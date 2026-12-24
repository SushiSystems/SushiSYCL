# shared_graphs

An internal module: the graphs behind `command_graph`, shared by the threads of a program.

| Header | Holds |
| --- | --- |
| `shared_graph.hpp` | `SharedGraph`, a graph that gets nodes, and the queues that record into it |
| `shared_executable.hpp` | `SharedExecutable`, a graph that is launched and updated |
| `launched_graph.hpp` | `LaunchedGraph`, a graph with the memory its kernels borrow and its last launch |

## Recording

A `SharedGraph` has a queue of its own that records only, for commands added node by node. Other
queues of the same device and context record into it between `start_recording()` and
`stop_recording()`. An in-order queue that comes back goes on behind its last node. With the last
share of the graph every recording ends.

## Launches

`launch_on()` puts each launch behind the one before it. An in-order queue that got the launch
before has that order already; any other queue gets the last launch as one more dependency. The lock
of the graph is held while the queue takes the launch, so two threads cannot give the same graph at
once.

## Updates

`update()` takes a graph with the same topology. It changes the `ExecutableGraph` in place where
that is possible. Otherwise it builds a new `LaunchedGraph` and retires the old one, which a launch
may still use. Commands the device refuses in any object are refused at once, and the graph stays as
it was. An update that failed half-way in the driver and could not be replaced leaves a graph no
launch may follow, until an update builds a new one.

## End

The last share of a `SharedExecutable` hands the `LaunchedGraph` to `RetiredObjects`
(`modules/api/shared_queue/`). It ends once its last launch has.

A call that a program should not have made returns `Status::GraphMisuse` and writes one `ERROR`
line.

The module depends on `event_tickets`, `graph`, `graph_recording`, `shared_queue` and `status`, and
its sources on `logging`.

The tests are in `tests/api/shared_graphs/`.
