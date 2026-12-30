# driver

An internal module: `applications/sushisycl_cxx` builds the `sushisycl++` program from it and no
consumer includes its headers. It turns one compile line into the commands its targets need and
starts them (`docs/design/COMPILATION/README.md`).

- `SushiSYCL/driver/compile_driver.hpp`: `CompileDriver`, the whole path of a line. A line without
  `-fsycl` goes to its own compiler unchanged. A line with it is compiled by the front end for the
  targets it names, or refused with one line that says why.
- `SushiSYCL/driver/device_target.hpp` and `device_compiler.hpp`: `DeviceTarget`, the interface of a
  target, and `DeviceCompiler`, what a target adds to a device pass and makes of its output. A new
  target is a module that implements both and one row in the table `compile_program()` builds.
- `SushiSYCL/driver/target_table.hpp`: `TargetTable`, which finds the target of each name in a list and
  what the words `this-machine` and `any-machine` stand for. `machine_devices.hpp`: `MachineDevices`,
  the devices of the machine, which it asks for `this-machine` alone.
- `SushiSYCL/driver/device_pipeline.hpp`: `DevicePipeline`, the passes of one source for the targets
  that have a device pass, and the host pass that takes their image.
- `SushiSYCL/driver/object_host_pass.hpp`: `ObjectHostPass`, the host pass of an object, which runs
  beside the device passes. `object_section.hpp`: `fill_section()`, which then puts the image into the
  object, in ELF or COFF.
- `SushiSYCL/driver/front_end.hpp`: `FrontEnd`, the one place that knows clang's SYCL flags.
  `front_end_jobs.hpp` and `host_job.hpp` read the `-cc1` line the front end prints for the host.
- `SushiSYCL/driver/process_runner.hpp` and `system_process_runner.hpp`: the interface that runs a
  program or starts one beside the driver, and its implementation over `CreateProcessW` and
  `posix_spawn`.
- `SushiSYCL/driver/file_store.hpp` and `system_file_store.hpp`: the interface that reads and writes
  files, and its implementation over the file system. `path_for_tools()` names a file for a tool that
  opens no path over 260 characters on Windows, as `ptxas` does.
- `SushiSYCL/driver/driver_settings.hpp`: where the tools are, from `sushisycl.toml` and the
  environment.
- `SushiSYCL/driver/device_tool.hpp`, `dependency_file.hpp`, `integration_header.hpp`,
  `temporary_files.hpp`: one step of the pipeline each.
- `SushiSYCL/driver/launch_line.hpp`, `sycl_options.hpp`, `response_file.hpp`: the parts of a
  command line.

The module depends on `runtime/device_image`, whose writer packs the image, on the standard library
and on the operating system.

## The command line

```
sushisycl++ [--front-end <clang++>] [--passthrough-launcher <word>]... --launch <compiler> <arguments>
sushisycl++ [--front-end <clang++>] <arguments>
sushisycl++ --expand-targets <a>,<b>
```

The first form is what a build system runs, with its own compiler after `--launch`. The second is
typed by hand. The third compiles nothing and prints the names a list of targets stands for, one per
line.

| Option | Meaning |
| --- | --- |
| `--front-end` | The clang++ that compiles lines with `-fsycl`. Without it: the compiler after `--launch`, then the settings below |
| `--passthrough-launcher` | One word put before the compiler of a line without `-fsycl`, such as `ccache`; repeated for a launcher of several words |
| `--launch` | The compiler of the build follows, then its arguments |
| `--expand-targets` | The list to print, with names and words as `-fsycl-targets=` takes them |
| `-fsycl`, `-fno-sycl` | The last of the two decides whether the line is a SYCL line |
| `-fsycl-targets=<a>,<b>` | The targets, required with `-fsycl`; the last one on the line counts. `host`, `nvidia_gpu_sm_<NN>`, `nvidia_gpu_sm_<NN>-generic`, `amd_gpu_gfx<NNNN>`, `amd_gpu_gfx<N>-generic` and `spir64` exist, and two words, below |
| `-fsycl-device-line-tables` | Device code keeps the line of each instruction, for a profiler. `-g` alone keeps it in host code only |

A line is refused, with exit code 1, for a target no module claims, for `-fsycl` without targets,
for any other `-fsycl-` or `-fno-sycl-` option, and for `cl` or `clang-cl` on a SYCL line. The value
of `-Xclang`, `-Xpreprocessor`, `-Xassembler`, `-Xlinker` and `-mllvm` belongs to the tool it is
handed to and is never read as an option.

Options are also found inside `@file` arguments, quoted as GNU tools quote them, which is what CMake
writes for clang++ on every system. `--rsp-quoting=windows` with an `@file` is refused.

| Word | Stands for |
| --- | --- |
| `this-machine` | `host` and one name for each GPU that the runtime's plugins find on the machine. A GPU whose tools `sushisycl.toml` does not name is left out, and a note says so |
| `any-machine` | `host`, `nvidia_gpu_sm_75-generic`, the four generic names of AMD's families and `spir64`, whose code runs on every GPU SushiSYCL supports. The compile stops when tools are missing |

A word may stand beside names, as in `any-machine,nvidia_gpu_sm_86`, and each target is compiled once.
A build system writes the names `--expand-targets` prints on its lines and not the word, since a word
means other GPUs on another machine and a compiler cache compares the text of lines.

With a GPU target a line compiles one source. A line with several is refused, since each source gets
an image of its own.

## What a line with a GPU target leaves behind

The files between the passes lie in `<object>.sushisycl/`, which the driver deletes after the host
pass and keeps with `-save-temps`. The dependency file of the line also lists what the device passes
read. A source without a kernel becomes a plain object, and the driver prints one line that says so.

`integration.hpp` tells the host pass's assembler to place `device.image`, so the compiler holds no
byte of it. A line that ends in assembly or LLVM code is assembled after the folder is gone, and its
header embeds the image instead.

A line that precompiles a header writes the host's precompiled header as `<name>` and one for each
GPU target as `<name>.<target>`; `-include-pch <name>` then gives each pass its own.

## The headers of a device pass

`CompileDriver` may be given a folder of headers that device passes read before those of the
system. `sushisycl++` names `sushisycl_device_headers/` beside itself. The `<wchar.h>` in it keeps
the x86 vector intrinsics out of a device pass on Windows, unless the source includes them by name
(`docs/design/COMPILATION/COMPILE_SPEED.md`). With GCC's library the `<cmath>` lets a kernel call
`std::lround` (`docs/design/COMPILATION/CODE_GENERATION.md`) and the `<complex>` the functions of
`std::complex` (`docs/design/DEVICE_LIBRARY/README.md`).

## Settings

The driver reads `sushisycl.toml` in the folder of its program:

```toml
format_version = 1
front_end = 'C:/llvm/bin/clang++.exe'
nvidia_tools = 'C:/cuda'
amd_tools = 'C:/rocm/lib/llvm'
plugins = '.'
```

| Key | Names | Variable that comes before it |
| --- | --- | --- |
| `front_end` | The clang++ that compiles lines with `-fsycl` and name neither a compiler nor `--front-end` | `SY_FRONT_END` |
| `nvidia_tools` | The folder with `ptxas` in `bin/` and libdevice in `nvvm/libdevice/` | `SY_NVIDIA_TOOLS` |
| `amd_tools` | The `lib/llvm` folder of a ROCm | `SY_AMD_TOOLS` |
| `plugins` | The folder of the runtime's plugins, seen from that of the program, for `this-machine` | `SY_PLUGINS` |

Paths stand in single quotes, which leave a backslash alone. A key that is missing or empty names
nothing, and a compile that needs it stops with one line that names both the key and the variable.
Without the file, the variables alone count.

| Version | The reader |
| --- | --- |
| 1 | Reads it; it is the current one |
| Any other | Refuses the line and names both versions |

## Long lines

Windows starts no program with a line over 32,766 characters. The runner then writes the arguments
to a file of its own in the temporary folder, passes `@file` and deletes the file when the program
ends, as clang's driver does for the tools it starts. A program that reads no such files, such as
`ccache`, is not started and the line is refused with that reason.
