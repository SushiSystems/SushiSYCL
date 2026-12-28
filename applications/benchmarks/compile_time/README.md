# applications/benchmarks/compile_time

Compiles the same sources the way several build trees do, one tree per toolchain, and prints the
processor time of each compile. It shows what a one-file rebuild costs with DPC++ and with SushiSYCL.

The trees belong to any project built with CMake and Ninja or Makefiles, configured with
`CMAKE_EXPORT_COMPILE_COMMANDS` on. The benchmark reads each `compile_commands.json`, runs the line of
the source with its object in the temporary folder, and writes nothing into a tree. A generated
header or a precompiled one a line names has to be there, so the tree is built once before.

[`docs/reference/BENCHMARKS.md`](../../../docs/reference/BENCHMARKS.md) has the recorded results, and
`results/` the files they come from.

## What is timed

A sample is one compile from its start to its end. The time is what the compiler and every program it
starts take on the processors, in user and in system code, so another build on the machine disturbs
it less than elapsed time. The compiles take turns, one sample each. Every source has a line per tree
with the median, the least and the most of its samples:

```
runtime_probe_kernels.cpp dpcpp 10.98 s (10.71-11.40)
runtime_probe_kernels.cpp sushisycl 6.12 s (6.03-6.35)
```

A compile that fails ends the run with `<source> <tree> wrong` and exit code 1.

## Options

| Option | Default | Sets |
| --- | --- | --- |
| `--tree NAME=FOLDER` | `sushisycl` and this build tree | A build tree and the name its lines get; given once per tree |
| `--launcher NAME=COMMAND` | The `sushisycl++` of this tree, then `--launch` | What starts the lines of the tree NAME that have `-fsycl`, since CMake exports no launcher |
| `--source PATH` | `applications/benchmarks/launch/kernel_paths.cpp` | The end of a source's path, long enough to name one source of each tree; given once per source |
| `--samples N` | 3 | The timed compiles of each line |
| `--results PATH` | The terminal | The file the lines go to |

SushiRuntime with both toolchains, from its checkout:

```bash
sy bench compile_time -- \
    --tree dpcpp=<SushiRuntime>/build/default-release \
    --tree sushisycl=<SushiRuntime>/build/sushisycl-release \
    --launcher "sushisycl=<SushiSYCL>/bin/sushisycl++ --front-end <clang++ 23> --launch" \
    --source runtime_context.cpp \
    --source runtime_probe_kernels.cpp
```

The links are not in here: Ninja's export has none. `sr build --report` prints the time of every
link of a build.

## Files

- `main.cpp`: the defaults, the temporary folder and the order of the steps.
- `run_options.hpp`: the command line.
- `compile_database.hpp`: the reader of `compile_commands.json`. It takes the form CMake writes and
  refuses any other JSON.
- `command_words.hpp`: the words of a line, by the rules of Windows programs or of the shell.
- `compile_case.hpp`: one source in one tree, with its launcher and its object.
- `compile_timing.hpp`: the turns and the printed lines.
- `processor_clock.hpp`: the processor time of the started programs; a job object on Windows, the
  resource usage of the children on Linux.
