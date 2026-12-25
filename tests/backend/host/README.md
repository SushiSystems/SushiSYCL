# tests/backend/host

- `test_host_backend/test_device.cpp`: the platform, the device and its answers for a made-up CPU.
- `test_host_backend/test_kernels.cpp`: a kernel runs once per item, the stream keeps the kernel
  object with its alignment, and a launch in groups it was not compiled for is refused.
- `test_host_backend/test_groups.cpp`: work-items know their places, groups on four workers wait at
  their barriers, each has the dynamic local memory of the launch, and groups that wait for each
  other all have a thread.
- `test_host_backend/test_foreign_objects.cpp`: a stream or a marker of another backend is refused.
- `test_host_backend/test_copies.cpp`: copies, copies of rows, and sets of 1, 2 and 4 bytes.
- `test_host_backend/test_markers.cpp`: when a marker is reached, a wait on a pool of one worker,
  and the time between two markers.
- `test_host_backend/test_order.cpp`: 2,000 commands per stream stay in order on four streams filled
  by four threads, and across two streams that wait for each other.
- `test_host_backend/test_memory.cpp`: alignment, pointer queries and refusals of the USM.
- `test_host_backend/test_queue.cpp`: the runtime's queue over the real device: 2,000 kernels take
  turns on two queues, eight threads wait for marks and drop them, and memory is freed behind a
  kernel.
- `test_host_backend/test_plugin.cpp`: the built plugin is loaded, listed and runs a kernel of the
  test program, and its objects are foreign to the same code linked into that program.

| Helper | Holds |
| --- | --- |
| `host_launch.hpp` | Opens the device on a made-up CPU and turns a callable into a launch |
| `gate_kernel.hpp` | A kernel that keeps its stream waiting until the test lets it go on |
