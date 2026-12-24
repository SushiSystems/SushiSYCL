# tests/backend/launch_groups

- `test_launch_groups.cpp`: the caller's groups are kept, a plain range is covered by full groups of
  one dimension, and groups past a device's limits are found. Too many groups of a slow dimension
  move to the last one, unless that takes too few as well.
