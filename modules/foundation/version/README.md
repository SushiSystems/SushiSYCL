# version

`SushiSYCL/version/version.hpp` declares the library version: `K_VERSION_MAJOR`,
`K_VERSION_MINOR`, `K_VERSION_PATCH` and `K_VERSION_STRING`, in the namespace `SushiSYCL`.
`runtime_version()` returns the version of the loaded library; a consumer compares it with
`K_VERSION_STRING` to learn whether the library is the one its headers describe.
`SushiSYCL/version/export.hpp` defines `SUSHISYCL_API`, which marks what the shared
library exports. The module depends on the standard library alone.

`CMakeLists.txt` of this module compares `K_VERSION_STRING` with the version `project()` declares
in the root `CMakeLists.txt` and stops the configure step when they differ.

The test is in `tests/foundation/version/`.
