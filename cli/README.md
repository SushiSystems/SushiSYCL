# cli

The `sy` command line interface. `sushisycl/cli.py` parses the five commands, `build`, `test`,
`bench`, `run` and `check`, registers the shared `package` command, and `sushisycl/services/project.py` does the work. The `docs` group, with its one command
`bundle`, the config loader, the console, the process runner and the CMake driver come from
sushicore, at the version `pyproject.toml` pins. `tests/` is the pytest suite:
`cd cli && python -m pytest tests -q`.

## config.py

Configuration is layered, lowest precedence first: built-in defaults, `config.toml`,
`config.local.toml`, then `SY_*` environment variables such as `SY_CXX`. SushiSYCL pins no
toolchain: `sy` builds with the pinned `cxx`, else `bin/clang++` of the toolchain `llvm_root` names,
else a clang++ on PATH, else CMake's platform default. A found compiler with a found ninja takes the
Ninja generator; with no compiler CMake chooses its own. On Windows the configure is also handed
the vcpkg tree of `vcpkg_root` as `CMAKE_PREFIX_PATH`, where `find_package` finds GoogleTest; without
`vcpkg_root` it is the tree of the shared dependency root, when that holds one.

Inside a SushiHub workspace the workspace's shared configuration is layered into this one; it is
where `llvm_root`, `vcpkg_root` and the tool paths come from. The
workspace is the folder `SUSHISTACK_HOME` names, else the one the module's `[link]` pointer
names, else the nearest parent holding `.sushistack`. A standalone checkout has none and reads
only its own files.

## host.py

The `Host` port is how `sy` reads the environment and finds an executable: `environment()` (a copy),
`variable(name)` and `which(name)`. `host_system.py` answers it from `os.environ` and `shutil.which`;
`host_memory.py` answers it from two maps, for tests. `Config.resolved_compiler`, `resolved_ninja`,
`resolved_generator` and `is_multi_config`, `load_config` and `env.load_build_env` take a `host`; none
means the system one.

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

With a compiler found, cmake and ctest run under the environment of the host (the process's), with the compiler's
folder first on PATH and, on Windows with `vs_vcvars` set, the Visual Studio environment that
`vcvars64.bat` produces, cached in the build tree.

## services/project.py

Debug is the default type; `sy bench` runs the release one. A tree is `build/<name>-<type>`,
with the names `default`, `asan` and `tsan`, so each sanitizer and each type has a tree of its own
and switching rebuilds nothing. A configure refuses a tree configured as another type, and a
`-D CMAKE_BUILD_TYPE`; it also refuses a tree whose builds the owner stopped, and installs the
memory gate of sushicore (`build_admission`) with the compiler cache. The compile runs at the
hardware thread count. `sy build --report` prints and writes the report of the build. `sy test` leaves the quarantined tests out. `sy test --package`
installs the tree, builds `tests/package/` against the install and runs its test. `sy build
--benchmarks` turns on `SY_BUILD_BENCHMARKS`, and `sy bench` runs every `sy_bench_*` program in
`build/default-release/benchmarks/Release/` in name order. `sy check` runs the nine shared checkers and, with
`--rule`, only those whose `--list-rules` names the rule.
Each of `build`, `test`, `bench`, `run` and `check` takes a `Workspace`: the root, the configuration,
the console, the command runner and, when given, the environment the commands run under. `sy`
passes the checkout it runs in; a test passes a scratch checkout over sushicore's `RecordingRunner`
and `RecordingConsole`, which start nothing.
