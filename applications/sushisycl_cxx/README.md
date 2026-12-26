# sushisycl_cxx

Builds `sushisycl++`, the compiler launcher that compiles C++ sources with SYCL kernels. Its command
line is in `modules/compiler/driver/README.md`.

- `compile_program.hpp`: `compile_program()` builds the target table, runs the driver and prints
  `sushisycl++: error: <reason>` for a line it refuses.
- `main_linux.cpp` and `main_windows.cpp`: the entry points. Each hands over the arguments, the
  folder of the program and a reader of environment variables; the Windows one converts them between
  UTF-16 and UTF-8.

- `device_headers/wchar.h`: what a device pass reads in place of Microsoft's `<wchar.h>`. It hands
  that header on without the x86 vector intrinsics; elsewhere it only hands the system's on.

The target table holds `host`, `nvidia_gpu_sm_<NN>`, `amd_gpu_gfx<NNNN>` with the generic names of
AMD's families, and `spir64`.

`sy build` puts the program in `build/<tree>/applications/`, with a `sushisycl.toml` that holds the
paths the tree was configured with and the folder `sushisycl_device_headers/`. The CMake package
installs all three and names the program
`SushiSYCL::Compiler`.
