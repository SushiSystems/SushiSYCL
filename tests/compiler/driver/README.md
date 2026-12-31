# tests/compiler/driver

- `test_compile_driver.cpp`: which command a line starts, through a runner that records commands and
  starts nothing, and one row per refused line.
- `test_target_table.cpp`: what `this-machine` and `any-machine` stand for, over a machine whose devices
  the test lists, and what is said about a GPU that is left out.
- `test_launch_line.cpp`, `test_sycl_options.cpp`, `test_response_file.cpp`, `test_front_end.cpp`: the
  parts of a line. The quoting rows were checked against clang 23 reading the same files.
- `test_system_process_runner/`: real processes. `test_arguments.cpp` starts `sy_argument_writer` and
  compares what it received, a line of over 40,000 characters included; `test_running_program.cpp`
  starts it beside the test and ends it; `test_signals_linux.cpp` ends a shell with a signal.
- `test_device_pipeline/test_passes.cpp`: the commands a line with GPU targets starts, in order, and the files it
  leaves, over a scripted runner and files in memory.
- `test_device_pipeline/test_arithmetic.cpp`: the LLVM code a real clang++ writes for the device pass
  of a line. A signed sum may not overflow, unless the line asks for sums that wrap; clang for MSVC
  lets them wrap without being asked. Skipped without a clang++ that compiles kernels.
- `test_object_host_pass.cpp`: the object, the image in it and the messages of a host pass that runs
  beside the device passes.
- `test_object_section.cpp`: a section filled in objects built field by field, an ELF one and COFF ones
  with the short and the long header.
- `test_front_end_jobs.cpp`, `test_host_job.cpp`: the lines clang prints with `-###`, recorded from
  clang 23.
- `test_dependency_file.cpp`, `test_integration_header.cpp`, `test_temporary_files.cpp`,
  `test_device_tool.cpp`: one step of the pipeline each.
- `test_driver_settings.cpp`: the settings file, and the variables that come before it.
- `test_system_file_store.cpp`: real files, with names outside ASCII and paths over the length Windows
  takes.
- `compile_device_target.cpp`, `compile_device_compiler.cpp`, `compile_process_runner.cpp`,
  `compile_file_store.cpp`, `compile_machine_devices.cpp`: the interfaces can be deleted through.
  `compile_compile_outcome.cpp`: a new outcome reports success.

| Helper | Holds |
| --- | --- |
| `argument_writer.hpp` | The program `sy_argument_writer`, which writes its arguments to a file, with an entry point per platform |
| `minimal_objects.hpp` | The smallest ELF and COFF objects with a section for an image |
| `../scripted_runner.hpp`, `../memory_files.hpp`, `../listed_devices.hpp` | A runner that answers from a list, files in memory and a machine with the devices a test lists, which the tests of the targets share |
| `../generated_code.hpp`, `../kernel_sources.hpp` | A fixture that starts the clang++ which compiles this tree's kernels and reads the code it writes, and the kernels it compiles, for the tests of the targets; without such a clang++ they are skipped |
