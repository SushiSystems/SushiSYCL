# tests/api/graph_recording

- `test_queue_recorder.cpp`: what a recorded command and a barrier wait for in each of the three
  orders, which dependencies are refused, and that a failure adds no node.
- `test_open_graph.cpp`: each graph has its own number, and a copy keeps the nodes of its moment.
