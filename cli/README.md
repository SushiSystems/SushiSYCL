# cli

The `sy` command line interface. `sushisycl/cli.py` parses the commands `build`, `test`, `bench`,
`run`, `conformance` and `check`, and a module of `sushisycl/services/` does the work of each. It
also registers sushicore's shared `clean`, `package`, `setup`, `doctor`, `link`, `unlink`, `devices`,
`backlog`, `design` and `map`. The `docs` group, with its one
command `bundle`, the config loader, the console, the process runner and the CMake driver come from
sushicore, at the version `pyproject.toml` asks for or a later one. `tests/` is the pytest suite:
`cd cli && python -m pytest tests -q`.

## config.py

Configuration is layered, lowest precedence first: built-in defaults, `config.toml`,
`config.local.toml`, then `SY_*` environment variables such as `SY_CXX`. `sy setup --toolchain
intel-llvm` installs the intel/llvm that `sushistack.deps.toml` pins. `sy` builds with the `cxx` of
the configuration, else `bin/clang++` of the toolchain `llvm_root` names, else a clang++ on PATH,
else CMake's platform default. A found compiler with a found ninja takes the Ninja generator; with
no compiler CMake chooses its own. On Windows the configure is also handed the vcpkg tree of
`vcpkg_root` as `CMAKE_PREFIX_PATH`, where `find_package` finds GoogleTest; without `vcpkg_root` it
is the tree of the shared dependency root, when that holds one. `nvidia_tools` and `amd_tools` go to
the cache variables `SY_NVIDIA_TOOLS` and `SY_AMD_TOOLS` of every tree. Without `nvidia_tools` the
first is the folder `sy setup` fetched NVIDIA's tools into. When neither exists, each tree keeps its
own value.

Inside a SushiHub workspace the workspace's shared configuration is layered into this one; it is
where `llvm_root`, `vcpkg_root` and the tool paths come from. The
workspace is the folder `SUSHISTACK_HOME` names, else the one the module's `[link]` pointer
names, else the nearest parent holding `.sushistack`. A standalone checkout has none and reads
only its own files.

## host.py

The `Host` port is how `sy` reads the environment and finds an executable: `environment()` (a copy)
and `which(name)`. `host_system.py` answers it from `os.environ` and `shutil.which`;
`host_memory.py` answers it from two maps, for tests. `Config.resolved_compiler`, `resolved_ninja`,
`resolved_generator`, `is_multi_config` and `env.load_build_env` take a `host`; none means the
system one.

## package_resolver.py

SushiSYCL links SushiLog as a built package and never compiles it in its own tree. The
`PackageResolver` port hands `sy build` the packages `sushistack.deps.toml` pins, on every build, so
a changed SushiLog reaches the next one. `package_resolver_system.py` asks the package store
sushicore keeps on the machine, which builds a missing package through the library's own command,
`sl`. `package_resolver_memory.py` answers from a value, for tests. A Debug tree and a sanitizer's
tree link the Release package. The configure gets `-DSushiLog_DIR`, and the tree remembers the
folders of the packages' runtime libraries, which go first on the path of every program `sy` starts.
A package that cannot be found or built is one error line and exit code 1.

## Package contract

SushiCore builds a SushiSYCL package for a consumer by running `sy build --type <type>
--build-dir build/pkg-<id> --lean` and then `sy package --build-dir build/pkg-<id> --prefix <p>
--no-archive --force` in this checkout. `--build-dir` names the tree below the checkout. `--lean`
builds no tests, applications or benchmarks (`SY_BUILD_TESTS`, `SY_BUILD_APPLICATIONS` and
`SY_BUILD_BENCHMARKS` off) and refuses `--benchmarks`. `build` always passes the tests and the
applications switches, so a tree switches between the two by reconfiguring. `package` is
sushicore's shared command. `SUSHISTACK_CXX` names a compiler that outranks the configured one.
`cli/sushistack.deps.toml` names this CLI in `[module] cli`.

## console.py

The console is built on first use, through sushicore's `LazyConsole`. Building it needs this
repository's `cli/` folder, so building it at import time would make `sy --help` fail outside a
checkout. `wired()` returns that `LazyConsole` without building it, so a test can check what the
module wires.

## env.py

With a compiler found, cmake and ctest run under the environment of the host (the process's), with
the compiler's folder first on PATH unless PATH finds that compiler by itself, its `lib` folder on
`LD_LIBRARY_PATH` outside Windows, and, on Windows with `vs_vcvars` set, the Visual Studio
environment that `vcvars64.bat` produces, cached in the build tree. sushicore's `CompilerBuildEnv`
composes it. A compiler in `/usr/bin` or `/bin`, and one named without a path, add no folder.

## services/

| Module | Holds |
| --- | --- |
| `build.py`, `cmake_steps.py` | `sy build`: when a tree needs a configure, the arguments of this machine, the two cmake steps |
| `testing.py`, `package_check.py` | `sy test`, and the consumer of `sy test --package` |
| `conformance.py`, `conformance_report.py` | `sy conformance`, and the reader of what the suite's programs reported |
| `installed_consumer.py` | The install of a tree and the build of a project of `tests/` against it |
| `bench.py`, `run.py`, `check.py` | `sy bench`, `sy run` and `sy check` |
| `checkers.py`, `clean_target.py` | The shared checkers and their rules; what `sy clean` acts on |
| `build_type.py`, `sanitizer.py`, `build_trees.py`, `tree_switches.py` | The types, the sanitizers, the tree of each pair, the switches of its contents |
| `workspace.py`, `service_console.py` | What a service acts on and prints through |

Debug is the default type; `sy bench` runs the release one. A tree is `build/<name>-<type>`, with
the names `default`, `asan` and `tsan`, so each sanitizer and each type has a tree of its own and
switching rebuilds nothing. A configure refuses a tree configured as another type, and a `-D
CMAKE_BUILD_TYPE`; it also refuses a tree whose builds the owner stopped, and installs the memory
gate of sushicore (`build_admission`) with the compiler cache. The compile takes the jobs of the
`build_jobs` key, else one per hardware thread. `sy build --report` prints and writes the report of
the build.

`sy test` leaves the quarantined tests out. `sy test --package` installs the tree, builds
`tests/package/` against the install and runs its test. `sy conformance` does the same with
`tests/package/conformance/`, the categories of SYCL-CTS, from the release tree, which it does not build; it
fails when a program names no device or prints no summary. `sy build --benchmarks` turns on
`SY_BUILD_BENCHMARKS`, and `sy bench` runs every `sy_bench_*` program in
`build/default-release/benchmarks/Release/` in name order; `sy bench <name> -- <options>` runs the
one of `applications/benchmarks/<name>/`, which stands at the top of the tree beside the runtime
library. `sy check` runs the shared checkers and, with `--rule`, only those whose `--list-rules`
names the rule.

Each command's function takes a `Workspace`: the root, the configuration, the console, the command
runner and, when given, the environment the commands run under. `sy` passes the checkout it runs in;
a test passes a scratch checkout over sushicore's `RecordingRunner` and `RecordingConsole`, which
start nothing.
