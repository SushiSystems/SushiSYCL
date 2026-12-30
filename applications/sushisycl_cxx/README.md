# sushisycl_cxx

Builds `sushisycl++`, the compiler launcher that compiles C++ sources with SYCL kernels. Its command
line is in `modules/compiler/driver/README.md`.

- `compile_program.hpp`: `compile_program()` builds the target table, runs the driver and prints
  `sushisycl++: error: <reason>` for a line it refuses.
- `backend_devices.hpp`: `BackendDevices`, the devices of the machine for the word `this-machine`. It
  loads the plugins of the runtime, so the program is compiled for the GPUs it can run on. No other
  line loads one.
- `printed_plugin_report.hpp`: `PrintedPluginReport`, which prints a note for a plugin that is left out.
- `main_linux.cpp` and `main_windows.cpp`: the entry points. Each hands over the arguments, the
  folder of the program and a reader of environment variables; the Windows one converts them between
  UTF-16 and UTF-8.

- `device_headers/wchar.h`: what a device pass reads in place of Microsoft's `<wchar.h>`. It hands
  that header on without the x86 vector intrinsics; elsewhere it only hands the system's on.
- `device_headers/cmath`: the `<cmath>` of a device pass. GCC's calls clang's built-in `lround` by
  name, which clang refuses in a kernel; here the call goes to the function `lround` instead.
- `device_headers/complex`: the `<complex>` of a device pass. GCC's calls functions of the C library,
  such as `cexpf`, which no GPU has; here it computes them from those of `<cmath>`.

The target table holds `host`, `nvidia_gpu_sm_<NN>` and `nvidia_gpu_sm_<NN>-generic`,
`amd_gpu_gfx<NNNN>` with the generic names of AMD's families, and `spir64`.

`sy build` puts the program in `build/<tree>/applications/`, with a `sushisycl.toml` that holds the
paths the tree was configured with and the folder `sushisycl_device_headers/`. The CMake package
installs all three, with a `sushisycl.toml` that names the installed plugins, and calls the program
`SushiSYCL::Compiler`.
