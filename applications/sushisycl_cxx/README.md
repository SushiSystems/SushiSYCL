# sushisycl_cxx

Builds `sushisycl++`, the compiler launcher that compiles C++ sources with SYCL kernels. Its command
line is in `modules/compiler/driver/README.md`.

- `compile_program.hpp`: `compile_program()` builds the target table, runs the driver and prints
  `sushisycl++: error: <reason>` for a line it refuses.
- `main_linux.cpp` and `main_windows.cpp`: the entry points. Each hands over the arguments and
  `SY_FRONT_END`; the Windows one converts them from UTF-16 to UTF-8.

`sy build` puts the program in `build/<tree>/applications/`. It is not installed yet: the CMake
package that carries it is COMPILATION phase 4.
