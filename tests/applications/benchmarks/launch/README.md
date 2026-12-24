# tests/applications/benchmarks/launch

- `test_run_options.cpp`: the defaults, each option, and what is said about a wrong command line.
- `test_launch_timing.cpp`: the order of the launches and the waits, the lines that are printed, and
  a run a refused launch ends.
- `test_bare_cuda_path.cpp`: the device, the argument and the stream of the loop, over functions
  that stand in for the driver.
- `test_core_queue.cpp`: commands and a wait on the device of the CPU, and a kernel whose code
  nobody has found.
- `test_kernel_paths.cpp`: each way launches and ends on the device of the CPU, and refuses a group
  that is too large.
- `compile_launch_path.cpp`: a way to launch is an interface.

No test looks at a time; that is what `sy bench launch` prints.
