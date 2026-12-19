# SushiSYCL manual

SushiSYCL is a SYCL 2020 implementation in C++26 for the SYCL libraries of the Sushi stack. The
repository holds its design and its build skeleton; the version module is the only code.

## Getting started

- [`getting_started/INSTALL.md`](getting_started/INSTALL.md): the two ways to install, standalone
  and with SushiHub.
- [`getting_started/BUILD_AND_TEST.md`](getting_started/BUILD_AND_TEST.md): installing `sy`,
  building, testing and checking.

## Reference

- [`reference/CHANGELOG.md`](reference/CHANGELOG.md)
- [`reference/GLOSSARY.md`](reference/GLOSSARY.md)
- [`backlog/README.md`](backlog/README.md)

## Working on SushiSYCL

- [`CONTRIBUTING.md`](CONTRIBUTING.md): what a change contains and how it lands.
- [`DOCUMENTATION_STYLE_GUIDE.md`](DOCUMENTATION_STYLE_GUIDE.md)
- [`design/README.md`](design/README.md) and [`backlog/README.md`](backlog/README.md)
- The tests: [`tests`](../tests/README.md) and [`tests/package`](../tests/package/README.md); the
  CLI: [`cli`](../cli/README.md), its tests [`cli/tests`](../cli/tests/README.md); the checkers:
  [`tools`](../tools/README.md).

## Modules

- foundation: [`version`](../modules/foundation/version/README.md)
