# Contributing to SushiSYCL

Contributions from outside Sushi Systems are not accepted yet. SushiSYCL is open source
under the Apache License 2.0; see [`LICENSE`](../LICENSE).

## Building and testing

```bash
pip install -e ./cli
sy build
sy test --label small --label medium --package
sy check
```

Every build and test goes through `sy`; [`BUILD_AND_TEST.md`](getting_started/BUILD_AND_TEST.md)
lists the commands.

## What a change contains

- A module is a folder under `modules/<tier>/` and one line in `cmake/SushiSYCLTiers.cmake`.
  A change that needs an edit to another module has drawn the boundary in the wrong place.
- A module depends on the C++26 standard library and Threads, and one that logs on SushiLog through
  `foundation/logging`. A new dependency is the owner's decision.
- Every public header has its test at the mirrored path under `tests/`, and every test names its
  size in its suite: `Small_`, `Medium_` or `Large_`.
- The module README, the pages under `docs/` that describe the change and a changelog line land
  in the same commit.
- `python -m sushicore.tools check .` is clean before the change is reported finished.
