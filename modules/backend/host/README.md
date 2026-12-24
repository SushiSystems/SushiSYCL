# host

The backend that runs kernels on the CPU, built as the plugin `sushisycl_backend_host`. The code is
an internal module, so its tests reach it without the plugin; `source/plugin_entry.cpp` alone
belongs to the plugin.

`SushiSYCL/host/host_backend.hpp` declares `HostBackend`, which finds one platform with one device.
The device's name, maker, threads and memory come from `cpu_info`.

## How work runs

A context owns one `WorkerPool` with a thread per hardware thread, and its streams share it.

- **A stream** keeps its commands in a lane. A call adds one command and returns. A worker runs the
  lane's commands one after the other, and an empty lane holds no worker. Two batches take turns:
  one is filled while the other runs, and their memory is reused.
- **A kernel over a range** is cut into four chunks per worker, and the idle workers help with them.
  The stream keeps a copy of the kernel object until the kernel has run.
- **A kernel with work-groups** is cut into its groups, and a worker takes one after the other. Each
  worker has a `WorkGroupRunner` of its own (`modules/backend/work_group_runner/`), which keeps its
  fibers and its local memory from launch to launch.
- **A kernel whose groups wait for each other** gets one thread per group from a second pool, which
  starts at the first such launch (`ResidentGroups`). There are as many threads as in the first
  pool, and `CooperativeLaunchCapability::most_groups` returns that number. One such launch runs at
  a time, and the worker of its lane waits for it.
- **A marker** is a count of commands of one stream. A lane that waits for a marker gives its worker
  back, and the stream that reaches the marker posts the lane again.
- **Lanes take turns.** After a batch, a lane goes behind the other waiting ones.
- **USM** is aligned memory of the process for all three kinds, at least 64 bytes aligned. An
  allocation larger than the machine's memory is refused.

The device reports groups of at most 1,024 work-items, sub-groups of 32 and 256 KiB of local memory,
and the caller of `launch` gives only groups that fit. A kernel compiled for a range and launched
with work-groups, or the other way round, returns `Status::Unsupported` and logs one `ERROR` line.
Of a kernel's forms, `HostKernelLoader` takes the code in the program itself and reads no device
image.

A call that finds no memory for its command returns `Status::OutOfHostMemory` and leaves the stream
as it was. A worker that finds none while it hands a lane on ends the program, since nobody is left
to report to.

The module depends on `allocation_table`, `backend_interface`, `cpu_info`, `device_architecture`,
`device_info`, `group_progress`, `logging`, `target_contract`, `target_host`, `version`,
`work_group_runner` and `worker_pool`.

The tests are in `tests/backend/host/`.
