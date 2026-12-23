# Install SushiSYCL

SushiSYCL installs in two ways. Both give the same checkout and the same `sy` command, and
neither needs the other: SushiHub is not required to build SushiSYCL, and a checkout made
without it joins a SushiHub workspace later without any change.

## Standalone

You need:

- Git, Python 3.11 or later and CMake 3.29 or later.
- A C++ compiler that accepts C++26: clang 17 or later. On Windows it is also no older than the
  installed MSVC standard library asks, which is 22 for Visual Studio 2026. `sy`
  takes `cxx` from its configuration, else the clang++ of a SushiHub toolchain, else a clang++ on
  the path, else the compiler CMake picks;
  [`BUILD_AND_TEST.md`](BUILD_AND_TEST.md), "Choosing the compiler", has the Windows detail.
- Ninja, optional. `sy` uses it when it finds one.
- GoogleTest for the tests, or network access once: with no copy installed the configure fetches a
  pinned release. `-D SY_BUILD_TESTS=OFF` builds the library without it.

SushiSYCL links one library of the stack, SushiLog, at the version `cli/sushistack.deps.toml` pins.
`sy setup` clones it, and the first `sy build` builds its package.

```bash
git clone https://github.com/SushiSystems/SushiSYCL.git
cd SushiSYCL
pip install -e ./cli
sy setup
python -m pip install ~/.sushisystems/sources/*/*/cli
sy build --type release
sy test --label small --label medium --package
```

The first `pip install` also installs `sushicore`, the command-line layer `sy` shares with the other
Sushi modules, from PyPI at the version `cli/pyproject.toml` pins. The second installs `sl`, the
command of SushiLog, which `sy build` runs to build it. PowerShell expands no `*` there, so name the
folder `sy setup` made under `~/.sushisystems/sources/sushilog/`.

`sy setup` also writes the tools it finds to `cli/config.local.toml`, and `sy doctor` says what is
missing. A SushiLog checkout beside this one is taken before the fetched one.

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
