# tests/applications/benchmarks/compile_time

- `test_run_options.cpp`: the defaults, the options that replace them, and what is said about a wrong
  command line.
- `test_compile_database.cpp`: the entries CMake writes, and the refusal of any other text.
- `test_command_words.cpp`: blanks, quotes and backslashes in a line.
- `test_compile_case.cpp`: the object of the run, the launcher before `-fsycl`, and a source a tree
  lacks or holds twice.
- `test_compile_timing.cpp`: the turns and the printed lines, over a clock and a runner of the test.
- `test_processor_clock.cpp`: a program of the system moves the clock, and this process does not.

No test looks at a compiler or at how fast one is; that is what `sy bench compile_time` prints.
