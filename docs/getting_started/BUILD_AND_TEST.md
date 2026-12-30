# Building and testing

`sy` builds, tests and checks SushiSYCL. Install it from the checkout, or through SushiHub as
[`INSTALL.md`](INSTALL.md) describes:

```bash
pip install -e ./cli
```

Every build and test goes through `sy`; do not call CMake, Ninja or CTest yourself.

## sy setup and sy doctor

`sy setup` fetches SushiLog as `cli/sushistack.deps.toml` pins it and records the tools it finds;
`--dry-run` shows what it would do and changes nothing. `--toolchain intel-llvm` also installs the
clang that compiles kernels for a GPU. `sy doctor` reports what a build needs and whether it is there.

## sy devices

Lists the GPUs and the processor with the level of each, `off`, `build`, `use` or `share`, and changes one:
`sy devices 3080 main`, or `sy devices --choose` for all of them in one view. The choice is kept in
`devices.txt` under `~/.sushisystems` and holds for every Sushi program of the machine.
[sushicore's page](https://github.com/SushiSystems/SushiCore/blob/main/source/sushicore/devices/README.md) describes the levels and the names.
SushiSYCL's own tests compile their kernels for the processor and for `SY_GPU_TARGETS`, whatever the
levels say, and a program built with it sees every device, `off` or not. `SY_DEVICE_FILTER` narrows what it sees.

## sy build

Asks for a built SushiLog package first, and builds one when there is none for this compiler; the
output says `reused` or `built`. Then it configures the tree when it needs it and builds the
library, the programs under `applications/` and the tests. `-D SY_HEADER_CHECKS=ON` also compiles
each public header alone.

```bash
sy build                      # debug, in build/default-debug/
sy build --type release       # its own tree, build/default-release/
sy build --sanitize address   # ASan and UBSan, in build/asan-debug/
sy build --sanitize thread    # ThreadSanitizer, in build/tsan-debug/
sy build -D SY_BUILD_TESTS=OFF
sy build -D SY_FRONT_END=<clang++>   # the clang that compiles sources with kernels
sy build --keep-going         # after an error, go on with every step that does not need it
sy build --report             # also times the edges and the memory the build used
```

Every build type has a tree of its own, so switching types never recompiles one. A configure
of a tree under another type than its own is refused. Each configure installs the memory gate
of sushicore, and the compile runs the jobs of the `build_jobs` key in `cli/config.toml`, else
one per hardware thread; `--report` prints the edges
per kind, the slowest ones and the lowest free memory, and writes `build_report.json` into the
tree. Benchmarks measure the type that ships: `sy build --benchmarks --type release`, then
`sy bench` for those of single modules, or `sy bench launch -- --samples 50` for one of
[`applications/benchmarks/`](../../applications/benchmarks/README.md) with its options.

## sy test

Builds when needed, then runs the tests. The quarantined ones are left out. Without a label it runs
`small` and `medium`; `large` needs `--filter` or `--all`. CTest writes a JUnit file under the
tree's `Testing` folder. After the run `sy test` prints one budget line, and it exits with 1 when a
test broke its time limit. A run with `--sanitize` judges no time limit, since the sanitizer slows
every test; its oracle is the sanitizer's report.

```bash
sy test                                # small and medium
sy test --label small --label medium   # what a pull request runs
sy test --filter 'Small_Version.*'     # the cases a GoogleTest filter names
sy test --filter 'Medium_Host*' --repeat 200   # again and again, until one fails
sy test --jobs 4                       # four tests at once
sy test --all                          # every size; the large ones need real hardware
sy test --label large --filter 'Medium_*'   # the tests with kernels on the GPUs of SY_GPU_TARGETS
sy test --package                      # also the consumer of the installed package
```

The cases of a program run in CTest tests named `<program>.<size>_shard_<i>of<N>`; `--filter`
reaches into them by the names of the cases, `<suite>.<case>`. `tests/README.md` describes the
shards.

`--package` installs the tree under its `package-prefix/` folder, builds `tests/package/` against it
and runs its programs, each compiled once as C++17 and once as C++26. The programs for
`this-machine` and `any-machine` are compiled as C++17 alone.

## sy conformance

Runs the buffer and accessor categories of Khronos's SYCL-CTS against the release tree, which
`sy build --type release` builds first. The first run fetches the suite from GitHub.

```bash
sy conformance                                      # on the host device
sy conformance -D SY_GPU_TARGETS=nvidia_gpu_sm_86   # also on that GPU
```

Each category prints the device it ran on and the cases it passed. `tests/package/conformance/README.md`
describes the project and what is changed in the suite.

## sy run

Runs a program the tree already holds. It does not build first; without the tree it names
`sy build` and exits 1.

```bash
sy run                                 # pick one of the built programs
sy run --pick --all                    # pick from every program, tests and benchmarks included
sy run sy_version_tests                # a program by name: an exact match, then a substring
sy run sy_version_tests -- --gtest_filter='Small_Version.*'   # what follows `--` reaches it
```

A pick prints the examples the build registered, each with the `@brief` of its source, and a
tree that registers none lists every program; `--all` lists every program of any tree. With no
name, the pick runs.
`--type` and `--sanitize` choose the tree, as they do for `sy build`.

## sy clean

Says which build trees it would remove, with their sizes, and removes them only with `--yes`.
Without it nothing is removed and the exit code is 2, so a script that expected the trees gone sees
that they are not; with no tree to remove the code is 0. `sy build` and `sy test` take no `--clean`: a build never removes a tree. One
configured with another generator, or for another source folder, is refused with a message that
names `sy clean`, because CMake cannot change either in place.

```bash
sy clean                              # list every tree, remove none
sy clean --yes                        # remove every tree
sy clean --type debug --yes           # remove build/default-debug only
sy clean --sanitize thread --yes      # remove the trees of one sanitizer
```

`--type` and `--sanitize` are repeatable. `--type` selects the plain tree of that type,
`--sanitize` the trees of that sanitizer, and with neither every tree is selected.

## sy check

Runs `python -m sushicore.tools check .` from the checkout root: every shared checker, the
repository's own checkers under `tools/` and the checker tests. `--report` and `--rule` run each
shared checker through its module instead, since the package command takes neither option.

```bash
sy check
sy check --report    # counts per rule, exit 0
```

## sy docs bundle

Writes the archive `docs.sushisystems.io` reads, in `build/docs/bundle`; `docs/publish.toml`
lists what goes in.

```bash
sy docs bundle --release 0.1.0
```

## Choosing the compiler

`sy` builds with `cxx` from `cli/config.local.toml` or `SY_CXX`, else the clang++ of the toolchain
`sy setup` or SushiHub installed, else a clang++ on PATH, else CMake's platform default. The
compiler must accept `-std=c++26`; CMake gives MSVC's `cl` no C++26, so it does not build this tree.
On Windows a clang++ needs Ninja, because the Visual Studio generator ignores the compiler, and the
Visual Studio environment: set `vs_vcvars` to `vcvars64.bat`, or run `sy` from a developer prompt. A
SushiHub workspace names both.

## The compiler of the kernels

Sources with kernels need clang 23 or later, because an older clang drops their kernels without a
word. The configure prints which one it took: `SY_FRONT_END` when it is set, else the compiler of
the tree when it is new enough. With neither, the tests that hold kernels are left out and
everything else is built. `sy build -D SY_FRONT_END=<clang++>` stays set in that tree.

LLVM's own clang 23 compiles kernels for the processor alone. A GPU's kernels need the clang of
intel/llvm, which has the attributes for work-group local memory and for the math functions of the
GPU's maker; with LLVM's the build stops at `unknown attribute 'sycl_device'`.
`sy setup --toolchain intel-llvm` installs intel/llvm 7.2.1, and `sy` takes its clang++ from
then on, unless `cxx` or `SY_CXX` names another.

Name a release, such as intel/llvm's 7.2.1, for speed. The nightly packages of intel/llvm check
themselves while they compile, and a source with many kernels takes them 1.4 to 1.6 times as long.
The configure warns about such a clang, whose `--version` prints `Build config: +assertions`.

Compiling kernels for a GPU takes the tools of its vendor. For an NVIDIA GPU `sy setup` fetches them,
about 130 MB of which 22 MB stay, once you accept NVIDIA's licence; `SUSHI_DEVICES=cpu,sm_86` asks for
them on a machine without such a GPU. `nvidia_tools` and `amd_tools` in `cli/config.local.toml` name
tools you already have for every tree, and so do the variables of the environment below; `-D` names
them for one tree, as long as neither is set and `sy setup` has fetched none.

| Variable | What it names |
| --- | --- |
| `SY_NVIDIA_TOOLS` | The folder that holds `ptxas` in `bin/` and libdevice in `nvvm/libdevice/`, such as a CUDA toolkit |
| `SY_AMD_TOOLS` | The `lib/llvm` folder of a ROCm |

`SY_GPU_TARGETS` is a CMake variable and is not read from the environment. It names the GPUs the
tests of one tree are compiled for and run on, and empty means none:
`sy build -D "SY_GPU_TARGETS=nvidia_gpu_sm_86;amd_gpu_gfx1036;spir64"`. `spir64`, the target of
Intel's GPUs, needs no tool beside the front end.

The configure writes both folders and the front end into `sushisycl.toml` beside `sushisycl++`, in
`build/<tree>/applications/`, and `sy build` configures a tree again when they change. The
environment variables `SY_FRONT_END`, `SY_NVIDIA_TOOLS` and `SY_AMD_TOOLS` come before that file.

## Where GoogleTest comes from

The configure prints the GoogleTest it took. On Windows `sy` names the vcpkg tree SushiHub
installed, `vcpkg_root` in the configuration or `SY_VCPKG_ROOT`, and CMake looks there first. On
Linux it is the distribution's `libgtest-dev`. With neither, the configure fetches the release
`cmake/SushiSYCLTests.cmake` pins. A copy found only through PATH, such as Miniconda's, is not used.
