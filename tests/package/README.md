# tests/package

An out-of-tree consumer of an installed SushiSYCL. It finds the package with `find_package`
and nothing else, refuses a target that hands it SushiSYCL's warnings or sanitizer, and
builds `consumer.cpp` against `SushiSYCL::SushiSYCL` twice, as C++17 and as C++26. A target that
raises the language mode of the C++17 program stops its compile. The program asks the installed
library for its version and fails unless it equals the one the tree builds. On Windows the
installed library file is copied beside the program, as a consumer of a shared library does.

`sy test --package` installs the build tree under `build/default-<type>/package-prefix/`, builds this project
in `build/default-<type>/package/` against it and runs both programs as tests.
