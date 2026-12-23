# tests/compiler/driver

- `test_compile_driver.cpp`: which command a line starts, through a runner that records commands and
  starts nothing, and one row per refused line.
- `test_launch_line.cpp`, `test_sycl_options.cpp`, `test_response_file.cpp`, `test_front_end.cpp`: the
  parts of a line. The quoting rows were checked against clang 23 reading the same files.
- `test_system_process_runner/`: real processes. `test_arguments.cpp` starts `sy_argument_writer` and
  compares what it received, a line of over 40,000 characters included; `test_signals_linux.cpp` ends a
  shell with a signal.
- `test_text_file.cpp`: a file with a name outside ASCII.
- `compile_device_target.cpp`, `compile_process_runner.cpp`: the two interfaces can be deleted through.

| Helper | Holds |
| --- | --- |
| `argument_writer.hpp` | The program `sy_argument_writer`, which writes its arguments to a file, with an entry point per platform |
