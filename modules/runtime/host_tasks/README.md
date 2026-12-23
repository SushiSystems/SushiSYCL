# host_tasks

An internal module: work of the program that runs on threads of the host, between points of queues.

| Header | Holds |
| --- | --- |
| `host_tasks.hpp` | `HostTasks`, which runs work behind marks and returns the mark of its end |
| `host_threads.hpp` | `HostThreads`, the threads, which may block; `HostThreadTask`, what one of them runs |

```cpp
const Mark end = tasks.run([] { return Status::Ok; }, {upload.mark().value()}).value();
compute.after(end);
```

Source: `tests/runtime/host_tasks/test_host_tasks.cpp`

`run()` returns at once. The work gets a thread when every mark before it is issued, waits there for
the device, and runs. It is destroyed before its end is reached, so whoever waits for the end finds
nothing of it left. The thread then gives the commands of the queues that were put behind the end.
Work behind a failure is destroyed without running, and its end carries the failure on.

A task that finds no idle thread gets a new one up to the limit the owner sets, and the threads
stay. Tasks that wait for one another by means of their own, such as a `std::latch`, need as many
threads as there are of them. When the system starts no more threads, a `WARN` line says so and
the ones there run every task.

The module depends on `status` and `submission`, and its sources on `logging`.

The tests are in `tests/runtime/host_tasks/`.
