# tests/device/shuffle_groups

- `test_shuffle_groups.cpp`: reductions, scans and a selection in groups of 1 to 256 work-items. Each
  value names a run of neighbours, and two runs join only when the second follows the first, so a
  value lost, repeated or taken out of order shows.
- `shuffled_host.hpp`: `ShuffledHost`, the host's sub-groups with the algorithms of the GPUs. Its
  lanes exchange a word through the host's own selection, which `tests/backend/work_group_runner/`
  tests.
