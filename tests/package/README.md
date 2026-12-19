# tests/package

An out-of-tree consumer of an installed SushiSYCL. It finds the package with `find_package`
and nothing else, refuses a target that hands it SushiSYCL's warnings or sanitizer, and
builds `consumer.cpp` against `SushiSYCL::SushiSYCL`. The program includes the version
header and fails unless the version it reads equals the one the tree builds.

`sy test --package` installs the build tree under `build/default-<type>/package-prefix/`, builds this project
in `build/default-<type>/package/` against it and runs the program as a test.
