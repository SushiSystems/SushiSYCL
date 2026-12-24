# graph

An internal module: commands of one device recorded into a graph, and the form in which the device
launches them.

| Header | Holds |
| --- | --- |
| `graph_node.hpp` | `GraphNode` and `NodeCommand`: no work, a kernel, a copy, a copy of rows or a set |
| `graph.hpp` | `Graph`, the nodes in the order they were added and what each waits for |
| `graph_stream.hpp` | `GraphStream`, a stream that adds the commands of one submission to a graph |
| `executable_graph.hpp` | `ExecutableGraph`, a graph a stream launches, and `build_executable()` |
| `update_outcome.hpp` | `UpdateOutcome`, what became of a graph that was to take other commands |
| `graph_capability.hpp` | `GraphCapability`, the builder of a backend that has graphs |
| `replayed_graph.hpp` | `ReplayedGraph`, which gives a stream the nodes one by one |
| `graph_scratch.hpp` | `GraphScratch`, the memory the kernels of a graph borrow |
| `graph_launch_command.hpp` | `GraphLaunchCommand`, a launch as a command of a queue |

A node waits only for nodes that were there before it, so the order they were added in is one they
can run in. Kernel objects are copied once and shared by every copy of a graph; `replace_launch()`
puts another one into a node.

`build_executable()` asks the context for a `GraphCapability` and replays the graph where there is
none. Whoever launches an `ExecutableGraph` sees to it that the launch before has ended, or is
behind a mark the stream waits for. `update()` answers with an `UpdateOutcome`: the object took the
commands, only a new object can take them, or some have changed and the object is not launched again.
A `Status` in its place says why the device takes the commands in no object; the object is then as
it was.

`GraphScratch::lend_to()` gives each kernel its own part of one block, as the kernels of a graph may
run at once, and waits until the counters in it are 0.

The module depends on `backend_interface`, `status`, `submission` and `usm`. The backends with
graphs are `cuda`, `hip` and `level_zero`, through `modules/backend/gpu_driver/`.

The tests are in `tests/runtime/graph/`.
