# dynamic_library

An internal module: it loads shared libraries while the program runs. One adapter per platform holds
the system calls.

- `SushiSYCL/dynamic_library/dynamic_library.hpp`: `DynamicLibrary::open()` returns the library or
  the system's reason for not loading it. The library is unloaded when its last `DynamicLibrary` is
  gone, or never after `keep_loaded()`. `symbol()` returns the address of an exported name.
- `SushiSYCL/dynamic_library/library_location.hpp`: `library_file_name()` gives the file name a
  library has on this system, `library_holding()` finds the binary around an address, and
  `pin_library_holding()` keeps that binary loaded until the process ends.

- `SushiSYCL/dynamic_library/named_function.hpp`: `NamedFunction<int(void*)>` calls a function of a
  library and knows its name, so whoever reports a failure does not write the name again.
- `SushiSYCL/dynamic_library/function_finder.hpp`: `FunctionFinder` fills such functions in by name
  and remembers the first one the library lacks.
- `SushiSYCL/dynamic_library/loaded_functions.hpp`: `load_functions()` fills a structure of them from
  a library, which stays loaded as long as anyone holds the structure, or says which one is missing.

`open()` takes two kinds of name, and neither is looked for in the current folder:

| Name | Windows | Linux |
| --- | --- | --- |
| Absolute path | That file; what it needs comes from its own folder, the program's folder or System32, never from `PATH` | That file; what it needs is found through its run path and the system's folders |
| Bare file name | System32 alone | The program's run path, `LD_LIBRARY_PATH` and the system's folders |

A file Windows cannot load gives a reason and opens no message box.

The module depends on the standard library and the operating system.

The tests are in `tests/foundation/dynamic_library/`.
