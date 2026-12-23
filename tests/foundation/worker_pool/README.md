# tests/foundation/worker_pool

- `test_worker_pool.cpp`: every task and every chunk runs once, a chunk knows the number of its
  thread, a task on the only thread finishes its own loop, several tasks run loops at once, and a
  task that waits is reported.
