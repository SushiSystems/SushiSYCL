# Repository

| ID | Pri | State | Title | Done when | Blocked by | Source | Origin | Opened |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| B-11 | P1 | blocked | sy setup installs no SushiLog CLI, so sy build says 'cannot run sl' on a clean machine | cli/pyproject.toml requires the sushicore release with the fix, and no page or CI step installs a library's CLI | external: a sushicore release that holds commit 1c2c0db | `.github/actions/setup-sy/action.yml` | dependency | 2026-12-23 |
