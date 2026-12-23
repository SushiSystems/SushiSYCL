# target_host

What the host pass of a kernel compiles into the consumer's binary, and how the host backend calls it.
Its headers compile from C++17 on.

- `SushiSYCL/target_host/range_chunk.hpp`: `RangeChunk`, consecutive items of a range, and
  `visit_chunk()`, which calls a function with the three indices of each. The inner loop runs over
  the last dimension alone.
- `SushiSYCL/target_host/host_kernel.hpp`: `HostKernel`, the table of one kernel type. Its address is
  the kernel's handle on the host device, and `run_range` runs the kernel over a chunk.
  `K_RANGE_KERNEL<Kernel>` is the table of a kernel over a range; naming it compiles the kernel's body
  into `run_range_chunk<Kernel>`.

The host backend calls `run_range` once per chunk and never per item, so the compiler sees the
kernel's body inside the loop.

`HostKernel` has no entry for a kernel with work-groups yet; `docs/design/DEVICE_LIBRARY/README.md`
says how fibers will run one.

The module depends on the standard library alone.

The tests are in `tests/device/target_host/`.
