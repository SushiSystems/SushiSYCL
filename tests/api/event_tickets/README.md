# tests/api/event_tickets

- `test_share.cpp`: a share is taken and given back once for each copy.
- `compile_event_reference.cpp`, `compile_queue_callbacks.cpp`, `compile_command_period.cpp`: the
  structs have standard layout, so a program and the library agree on them.
- `compile_recorded_ticket.cpp`: the name of a recorded command holds its graph and its node.
