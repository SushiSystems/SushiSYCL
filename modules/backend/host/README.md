# host

The backend that runs kernels on the CPU, built as the plugin `sushisycl_backend_host`. The code is
an internal module, so its tests reach it without the plugin; `source/plugin_entry.cpp` alone belongs
to the plugin.

`SushiSYCL/host/host_backend.hpp` declares `HostBackend`, which finds one platform with one device.
The device's name, maker, threads and memory come from `cpu_info`.

## How work runs

A context owns one `WorkerPool` with a thread per hardware thread, and its streams share it.

- **A stream** keeps its commands in a lane. A call adds one command and returns. A worker runs the
  lane's commands one after the other, and an empty lane holds no worker. Two batches take turns:
  one is filled while the other runs, and their memory is reused.
- **A kernel over a range** is cut into four chunks per worker, and the idle workers help with them.
  The stream keeps a copy of the kernel object until the kernel has run.
- **A marker** is a count of commands of one stream. A lane that waits for a marker gives its worker
  back, and the stream that reaches the marker posts the lane again.
- **Lanes take turns.** After a batch, a lane goes behind the other waiting ones.
- **USM** is aligned memory of the process for all three kinds, at least 64 bytes aligned. An
  allocation larger than the machine's memory is refused.

A launch with work-groups returns `Status::Unsupported` and logs one `ERROR` line; it needs the fibers of
`docs/design/DEVICE_LIBRARY/README.md`. The context offers
`HostKernelCapability` of `kernel_registry`, because a host kernel is code of the program and not of a
device image; its module cache finds no kernel.

A call that finds no memory for its command returns `Status::OutOfHostMemory` and leaves the stream
as it was. A worker that finds none while it hands a lane on ends the program, since nobody is left
to report to.

The module depends on `backend_interface`, `device_info`, `kernel_registry`, `target_host`, `cpu_info`,
`worker_pool`, `logging` and `version`.

The tests are in `tests/backend/host/`.
