# tests/api/queues

- `test_queue/test_kernels.cpp`, `test_handler.cpp`: kernels, with and without a command group. They
  are kernel sources, compiled in C++17 and in C++26.
- `test_queue/test_groups.cpp`: kernels with work-groups, their barriers and reductions, groups that
  wait for each other, and the sizes, the sub-groups and the promises of progress a launch is
  refused for, compiled in both modes.
- `test_queue/test_reductions.cpp`: reductions over a range and in work-groups, several in one
  kernel, over an empty range, with an operator without an identity and 60 at a time, compiled in
  both modes.
- `test_queue/test_host_tasks.cpp`: host tasks between kernels and copies in both orders, what they
  throw, a wait for themselves, the last share of their queue, and four threads of them, compiled in
  both modes.
- `test_queue/test_barriers.cpp`: what a barrier of a queue or a handler holds back, seen from a
  host task that would otherwise run too early.
- `test_queue/test_buffers.cpp`: kernels, host tasks, reductions, host accessors, sub-buffers,
  placeholders and four threads that share buffers, compiled in both modes.
- `test_queue/test_buffer_mutex.cpp`: kernels, host accessors and the program itself change the
  numbers of one buffer behind a mutex, from one thread and from three.
- `test_queue/test_buffer_copies.cpp`: 300 copies between random blocks against a loop over their
  elements, copies with pointers and `std::shared_ptr`, fills and `update_host`, in both modes.
- `test_queue/test_profiling.cpp`: the times of kernels, copies, fills and host tasks, a wait that
  does not count as work, and events without times, compiled in both modes.
- `test_queue/test_memory.cpp`: copies, fills, hints and their order, in a source without `-fsycl`.
- `test_queue/test_threads.cpp`: four threads on one queue, and two queues that wait for each other.
- `test_queue/test_identity.cpp`: the device, the context and the properties of a queue.
- `test_queue_commands.cpp`: the event of a command without work.
- `test_queue_access.cpp`: the exported functions, with a kernel slot made by hand.
- `test_held_accesses.cpp`: the host waits for a command with an accessor, and a group that throws
  leaves its buffers free.
- `test_copy_side.cpp`: the rows of an accessor and of a pointer.
- `test_command_slot.cpp`: a command kept in place, one kept on the heap and one that can only be
  moved.
- `test_kept_host_task.cpp`: the callable of a host task runs, throws and is destroyed as the
  library asks.
- `test_failure_handler.cpp`: which handler gets a failure and what a host task threw; without a
  handler the program ends.
- `compile_byte_rows.cpp`, `compile_region_fill.cpp`: the rows of a block; the kernel of a fill.
- `compile_host_task_request.cpp`, `compile_queue_request.cpp`: a request is plain data.
- `compile_queue_properties.cpp`: the properties of a queue.
- `compile_graph_state.cpp`: a queue names graphs without the module that defines them.
