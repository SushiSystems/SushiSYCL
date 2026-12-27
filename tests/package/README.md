# tests/package

An out-of-tree consumer of an installed SushiSYCL. It finds the package with `find_package`
and nothing else, refuses a target that hands it SushiSYCL's warnings or sanitizer and a package
without its licence, and builds `consumer.cpp` against `SushiSYCL::SushiSYCL` twice, as C++17 and as C++26. A target that
raises the language mode of the C++17 program stops its compile. The project maps its Debug build to
Release packages, as every Sushi repository does, and the installation it finds is a Debug one. The program asks the installed
library for its version and fails unless it equals the one the tree builds.

`sycl_consumer.cpp` includes `<sycl/sycl.hpp>` alone and uses it without a kernel: it finds the default
device, allocates USM, fills it and copies it, through the installed library and its installed host
plugin. It too is built as C++17 and as C++26.

`kernel_consumer.cpp` launches a kernel on the CPU. `add_sycl_to_target()` compiles it through the
installed `sushisycl++` in both modes. A second program mixes it with `host_part.cpp`, which takes a
standard header its target precompiles. A third names `second_kernel.cpp` in a second call of
`add_sycl_to_target()`, which adds the source and leaves the target's launcher as it was.

`precompiled_consumer.cpp` launches a kernel and includes no SYCL header. One program precompiles
`<sycl/sycl.hpp>` with CMake's `target_precompile_headers()`, and another borrows that header. A third
borrows it for one source, with `PRECOMPILED_FROM`, beside a source that takes a header of the target.

`machine_consumer.cpp` launches a kernel on the default device. One program is compiled for
`this-machine`, and one for `any-machine` where `sushisycl.toml` names the tools of NVIDIA and AMD. The
project refuses a compile line that holds the word itself.

The programs with a kernel are left out when the tree was built without `SY_FRONT_END`.

`conformance/` is a second consumer, of its own command `sy conformance`: the categories of SYCL-CTS
SushiSYCL answers to. Its README describes it.

`sy test --package` installs the build tree under `build/default-<type>/package-prefix/`, builds this project
in `build/default-<type>/package/` against it and runs the programs as tests. On Windows the
installed `bin` folder is on their `PATH`, where a program there looks for its libraries.
