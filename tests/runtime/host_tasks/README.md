# tests/runtime/host_tasks

- `test_host_tasks.cpp`: work runs behind its marks and holds the queues behind it, a failure skips
  it, it is destroyed before its end, and it may not wait for what is behind it. A thousand tasks
  behind random earlier ones check the order over eight threads.
- `test_host_threads.cpp`: a task that waits for another one does not keep it from running, one
  thread runs its tasks in their order, and no task is lost when the threads end.

The queues of these tests run over `modules/runtime/recording_backend/`.
