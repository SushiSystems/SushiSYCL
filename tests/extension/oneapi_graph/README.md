# tests/extension/oneapi_graph

Every test of this folder runs on the CPU, which has no graphs of its own, so the runtime gives it
the nodes one by one. `tests/backend/` tests the graphs of the GPU backends.

- `test_command_graph/test_nodes.cpp`: graphs of kernels a program builds node by node, their
  launches and their updates.
- `test_command_graph/test_recording.cpp`: graphs that queues record, and what is refused meanwhile.
- `compile_graph_macro.cpp`: the macro a program asks.
- `test_graph_members.cpp`: every way to launch a graph, and that launches follow each other.
- `test_graph_properties.cpp`, `test_node.cpp`: the properties, and what a node is.
- `test_graph_access.cpp`, `test_graph_share.cpp`: the calls into the library, and who keeps a graph.
