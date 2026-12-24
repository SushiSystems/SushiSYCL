# tests/runtime/graph

- `test_graph.cpp`: how nodes and what they wait for are kept, and when two graphs have the same
  topology.
- `test_graph_stream.cpp`: how the commands of one submission become nodes.
- `test_executable_graph.cpp`: a backend with graphs builds them, and any other gets the nodes.
- `test_replayed_graph.cpp`: what a stream gets at each launch, after a failure and after an update.
- `test_graph_scratch.cpp`: which memory the kernels of a graph borrow, when it is cleared and freed.
- `test_graph_launch_command.cpp`: a kept launch keeps its graph.
- `compile_graph_node.cpp`, `compile_graph_capability.cpp`: what an empty node is, and the name of the
  capability.

| Helper | Holds |
| --- | --- |
| `graph_commands.hpp` | Kernels that borrow memory, and copies, as nodes |
