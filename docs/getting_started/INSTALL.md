# Install SushiSYCL

From source SushiSYCL installs in two ways, and a release also carries a built package (below). Both
ways give the same checkout and the same `sy` command, and neither needs the other: SushiHub is not required to build SushiSYCL, and a checkout made
without it joins a SushiHub workspace later without any change.

## Standalone

You need:

- Git, Python 3.11 or later and CMake 3.29 or later.
- A C++ compiler that accepts C++26: clang 17 or later. On Windows it is also no older than the
  installed MSVC standard library asks, which is 22 for Visual Studio 2026. `sy`
  takes `cxx` from its configuration, else the clang++ of the toolchain `sy setup` or SushiHub
  installed, else a clang++ on the path, else the compiler CMake picks;
  [`BUILD_AND_TEST.md`](BUILD_AND_TEST.md), "Choosing the compiler", has the Windows detail.
- Ninja: needed on Windows, where the Visual Studio generator ignores clang++, and optional on
  Linux, where `sy` uses it when it finds one.
- GoogleTest for the tests, or network access once: with no copy installed the configure fetches a
  pinned release. `-D SY_BUILD_TESTS=OFF` builds the library without it.

SushiSYCL links one library of the stack, SushiLog, at the version `cli/sushistack.deps.toml` pins.
`sy setup` clones it, and the first `sy build` builds its package.

```bash
git clone https://github.com/SushiSystems/SushiSYCL.git
cd SushiSYCL
pip install -e ./cli
sy setup
sy build
sy test --package
```

`pip install` also installs `sushicore`, the command-line layer `sy` shares with the other Sushi
modules, from PyPI at the version `cli/pyproject.toml` asks for or a later one. `sy build` builds SushiLog with `sl`,
SushiLog's own command, which it runs from the SushiLog checkout and which needs no install.

`sy setup` also writes the tools it finds to `cli/config.local.toml`, and `sy doctor` says what is
missing. A SushiLog checkout beside this one is taken before the fetched one.

### A released package, without a build

From v0.0.2 on every [release](https://github.com/SushiSystems/SushiSYCL/releases) carries the
installed tree for Windows and Linux on x86-64, each with a `.sha256` file beside it:

| File | Runs on |
| --- | --- |
| `SushiSYCL-<version>-Windows-AMD64.zip` | Windows 10 and later, with the Visual C++ runtime |
| `SushiSYCL-<version>-Linux-x86_64.tar.gz` | glibc 2.39 and later, such as Ubuntu 24.04 |

Unpack it anywhere and name that folder in `CMAKE_PREFIX_PATH`; `find_package(SushiSYCL)` finds the
rest. The package holds no compiler and no vendor's tools, so two things are left to name:

- The clang++ that compiles kernels, 23 or later, and intel/llvm's when a kernel is for a GPU, such as
  that of [its release 7.2.1](https://github.com/intel/llvm/releases/tag/v7.2.1). A CMake project
  compiles them with its own compiler, or with the one `-D SUSHISYCL_FRONT_END=<clang++>` names. A line
  that starts with `sushisycl++` and names no compiler takes `front_end` in the file `sushisycl.toml`
  beside it.
- For an NVIDIA GPU, a folder with `ptxas` in `bin/` and libdevice in `nvvm/libdevice/`, such as a
  CUDA toolkit: `nvidia_tools` in the same file.

After `sy build --type release`, `sy package` writes an archive of the same form into the folder
`packages` of the build tree. It keeps the paths of the compiler and the tools that tree was
configured with.

## With SushiHub

```bash
hub add sushisycl            # clone it into the workspace
hub install-cli sushisycl    # put sy on the path
hub link sushisycl <path>    # adopt a checkout you already have, instead of hub add
```

`hub link` records where the checkout is and changes nothing in it. Inside a workspace `sy` also
reads the workspace's shared configuration: the compiler, CMake, Ninja, the Visual Studio
environment and the vcpkg tree with GoogleTest are the ones `hub install` put there.
[`cli/README.md`](../../cli/README.md), "config.py", says how it finds the workspace. After either
route, `sy build` and `sy test` are the commands above.
