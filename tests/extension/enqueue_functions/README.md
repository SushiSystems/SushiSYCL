# tests/extension/enqueue_functions

Every test gives its commands to the host device.

- `test_submit.cpp`: a command group with and without an event, and with an empty list of
  properties.
- `test_kernel_functions.cpp`: kernels, reductions and host tasks in a queue and in a command group.
  It is a kernel source, compiled in C++17 and in C++26.
- `test_memory_functions.cpp`: copies, fills and hints in a queue and in a command group.
- `test_barrier_functions.cpp`: what follows a barrier sees what stood before it.
- `compile_launch_config.cpp`: which ranges a configuration takes.
