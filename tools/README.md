# tools

This repository's side of the shared checkers, which run from the sushicore package with
`python -m sushicore.tools check .`:

| Path | Holds |
| --- | --- |
| `settings.py` | The settings the checkers read for this repository |
| `known_findings.toml` | The findings the checkers accept for now, each with its backlog ID |
| `tests/test_layering_table.py` | The test that holds `K_TIER_ORDER` of `settings.py` to the tier order of `cmake/SushiSYCLTiers.cmake`; the check command runs it |
| `tests/test_header_budget.py` | The test that keeps costly standard headers out of what a kernel includes (`docs/design/COMPILATION/COMPILE_SPEED.md`); the check command runs it |
| `hooks/commit-msg` | The git hook that judges a commit's message; `python -m sushicore.tools install-hooks .` points git at it |
