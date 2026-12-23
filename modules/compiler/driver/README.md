# driver

An internal module: `applications/sushisycl_cxx` builds the `sushisycl++` program from it and no
consumer includes its headers. It turns one compile line into the commands its targets need and
starts them (`docs/design/COMPILATION/README.md`).

- `SushiSYCL/driver/compile_driver.hpp`: `CompileDriver`, the whole path of a line. A line without
  `-fsycl` goes to its own compiler unchanged. A line with it is compiled by the front end for the
  targets it names, or refused with one line that says why.
- `SushiSYCL/driver/device_target.hpp`: `DeviceTarget`, the interface of a target. A new target is a
  module that implements it and one row in the table `compile_program()` builds.
- `SushiSYCL/driver/front_end.hpp`: `FrontEnd`, the one place that knows clang's SYCL flags.
- `SushiSYCL/driver/process_runner.hpp` and `system_process_runner.hpp`: the interface that starts a
  program, and its implementation over `CreateProcessW` and `posix_spawnp`.
- `SushiSYCL/driver/launch_line.hpp`, `sycl_options.hpp`, `response_file.hpp`, `text_file.hpp`: the
  parts of a command line.

The module depends on the standard library and the operating system.

## The command line

```
sushisycl++ [--front-end <clang++>] [--passthrough-launcher <word>]... --launch <compiler> <arguments>
sushisycl++ [--front-end <clang++>] <arguments>
```

The first form is what a build system runs, with its own compiler after `--launch`. The second is
typed by hand.

| Option | Meaning |
| --- | --- |
| `--front-end` | The clang++ that compiles lines with `-fsycl`. Without it: the compiler after `--launch`, then the environment variable `SY_FRONT_END` |
| `--passthrough-launcher` | One word put before the compiler of a line without `-fsycl`, such as `ccache`; repeated for a launcher of several words |
| `--launch` | The compiler of the build follows, then its arguments |
| `-fsycl`, `-fno-sycl` | The last of the two decides whether the line is a SYCL line |
| `-fsycl-targets=<a>,<b>` | The targets, required with `-fsycl`; the last one on the line counts. `host` is the one target today |

A line is refused, with exit code 1, for a target no module claims, for `-fsycl` without targets,
for any other `-fsycl-` or `-fno-sycl-` option, and for `cl` or `clang-cl` on a SYCL line. The value
of `-Xclang`, `-Xpreprocessor`, `-Xassembler`, `-Xlinker` and `-mllvm` belongs to the tool it is
handed to and is never read as an option.

Options are also found inside `@file` arguments, quoted as GNU tools quote them, which is what CMake
writes for clang++ on every system. `--rsp-quoting=windows` with an `@file` is refused.

## Long lines

Windows starts no program with a line over 32,766 characters. The runner then writes the arguments
to a file of its own in the temporary folder, passes `@file` and deletes the file when the program
ends, as clang's driver does for the tools it starts. A program that reads no such files, such as
`ccache`, is not started and the line is refused with that reason.
