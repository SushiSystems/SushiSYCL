# work_group_runner

An internal module: `WorkGroupRunner`, which runs the work-items of one work-group on the calling
thread. The host backend keeps one per worker.

| Header | Holds |
| --- | --- |
| `work_group_runner.hpp` | `WorkGroupRunner`, which implements `GroupServices` of `target_host`, and `GroupLaunch`, what the groups of a launch share |
| `local_memory.hpp` | `LocalBlock`, bytes that grow, and `StaticLocalMemory`, a piece per call |

## How a group runs

`run()` calls the kernel's `run_group`, a loop over the work-items on the thread's own stack. A
kernel that never waits ends there and takes no fiber.

- **A barrier** suspends the running work-item on its stack. The runner goes on with the next one on
  another fiber, and with the suspended ones when all have arrived. It stays in one sub-group as
  long as a work-item of it can run.
- **An exchange** writes the value of a work-item into a buffer and waits. The last one to arrive
  reads all values before the others go on. Two buffers per kind of group take turns.
- **Local memory** comes from blocks that the next group uses again. A kernel's calls for static
  memory are told apart by their order, so every work-item makes the same ones.

The fibers and the memory stay with the runner, so a second group of the same size allocates
nothing.

## What ends the program

A group whose work-items cannot all reach a barrier would wait for ever, and a kernel has no way to
report missing memory. A kernel may also ask for an operation the host device cannot do, such as a
product of matrix fragments. Each of the three writes one `FATAL` line and calls `std::terminate()`.

The module depends on `fiber`, `target_contract` and `target_host`, and its sources on `logging`.

The tests and the benchmark are in `tests/backend/work_group_runner/`.
