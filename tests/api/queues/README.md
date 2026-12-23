# tests/api/queues

- `test_queue/test_kernels.cpp`, `test_handler.cpp`: kernels, with and without a command group. They
  are kernel sources, compiled in C++17 and in C++26.
- `test_queue/test_groups.cpp`: kernels with work-groups, their barriers and reductions, and the
  sizes a launch refuses, compiled in both modes.
- `test_queue/test_reductions.cpp`: reductions over a range and in work-groups, several in one kernel,
  over an empty range, with an operator without an identity and 60 at a time, compiled in both modes.
- `test_queue/test_host_tasks.cpp`: host tasks between kernels and copies in both orders, what they
  throw, a wait for themselves, the last share of their queue, and four threads of them, compiled in
  both modes.
- `test_queue/test_memory.cpp`: copies, fills and their order, in a source without `-fsycl`.
- `test_queue/test_threads.cpp`: four threads on one queue, and two queues that wait for each other.
- `test_queue/test_identity.cpp`: the device, the context and the properties of a queue.
- `test_queue_commands.cpp`: the event of a command without work.
- `test_queue_access.cpp`: the exported functions, with a kernel slot made by hand.
- `test_command_slot.cpp`: a command kept in place, one kept on the heap and one that can only be
  moved.
- `test_kept_host_task.cpp`: the callable of a host task runs, throws and is destroyed as the
  library asks.
- `test_failure_handler.cpp`: which handler gets a failure and what a host task threw; without a
  handler the program ends.
- `compile_host_task_request.cpp`: a request is plain data.
- `compile_queue_properties.cpp`: the properties of a queue.
