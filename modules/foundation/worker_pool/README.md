# worker_pool

An internal module: `WorkerPool` of `SushiSYCL/worker_pool/worker_pool.hpp`, a fixed set of threads.

- `post()` queues a task. Tasks start in the order they were posted.
- `run_chunks()` calls a function once per chunk and returns after the last one. The calling thread
  takes chunks too, so a task may run a loop on a pool of one thread. The threads that have no task
  take chunks from the same atomic counter. A loop allocates nothing once the pool's list of
  loops has held as many at once.
- `has_waiting_task()` tells a long task that others wait for a thread.
- The destructor runs the tasks still waiting.

A thread takes a waiting task before it helps with a loop. A task or a chunk that throws ends the
program.

The module depends on the standard library alone.

The tests are in `tests/foundation/worker_pool/`.
