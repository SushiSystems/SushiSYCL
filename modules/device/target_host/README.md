# target_host

What the host pass of a kernel compiles into the consumer's binary, and how the host backend calls
it. Its headers compile from C++17 on.

- `SushiSYCL/target_host/range_chunk.hpp`: `RangeChunk`, consecutive items of a range, and
  `visit_chunk()`, which calls a function with the three indices of each. The inner loop runs over
  the last dimension alone.
- `SushiSYCL/target_host/group_items.hpp`: `visit_group_items()`, which calls a function with the
  `WorkItemPlace` of each work-item of a group that has not started.
- `SushiSYCL/target_host/host_kernel.hpp`: `HostKernel`, the table of one kernel type. Its address
  is the kernel's handle on the host device. `run_range` runs a kernel over a chunk and `run_group`
  the work-items of a group; `K_RANGE_KERNEL<Kernel>` and `K_GROUP_KERNEL<Kernel>` are the tables of
  the two forms, and naming one compiles the kernel's body into its loop.
- `SushiSYCL/target_host/group_context.hpp`: `GroupContext`, the group a thread runs, and
  `GroupServices`, the functions by which a work-item waits, gets memory and refuses an operation.
- `SushiSYCL/target_host/host_target.hpp`: `HostTarget`, the host's side of `target_contract`.
- `SushiSYCL/target_host/host_atomics.hpp`: `HostAtomics`, its atomic operations, and
  `native_order.hpp`, the compiler's numbers for the orders.
- `SushiSYCL/target_host/host_math.hpp`: `HostMath`, which calls `<cmath>` and adds what that lacks.
  `sinpi` and `cospi` take off whole quarter turns first, so they are exact there.
- `SushiSYCL/target_host/host_half.hpp`: `HostHalf`, the conversions of 16-bit numbers without the
  compiler's helper functions, which clang does not link on Windows.
- `SushiSYCL/target_host/host_architecture.hpp`: `K_HOST_ARCHITECTURE`, the instruction set the host
  is compiled for, or 0 for one the architecture numbers have no family for.
- `SushiSYCL/target_host/current_target.hpp`: makes `HostTarget` the `CurrentTarget` of a pass.

The host backend calls `run_range` once per chunk and `run_group` once per group while no work-item
waits, so the compiler sees the kernel's body inside the loop.

The compiled kernel knows no backend. `run_group` leaves its `GroupContext` in a variable of the
thread, `HostTarget` reads it there, and the backend behind `GroupServices` suspends and resumes the
work-items (`modules/backend/work_group_runner/`). One work-item of a group runs at a time, so the
last one to arrive at a barrier combines a reduction for all of them.

The module depends on `target_contract`.

The tests are in `tests/device/target_host/`.
