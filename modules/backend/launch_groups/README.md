# launch_groups

An internal header-only module: the groups a GPU runs a launch in. A GPU launches groups and knows no
plain range.

| Name | Does |
| --- | --- |
| `LaunchGroups` | Holds the number of groups and the size of one, per dimension |
| `launch_groups()` | Returns the groups of a launch: the caller's own, or full groups of `K_GPU_RANGE_GROUP_SIZE` work-items in one dimension that cover a plain range |
| `GridLimits`, `is_within()` | Hold how many groups and work-items one launch of a device takes, and say whether the groups fit |

A plain range smaller than one group runs in one group of its size. In a larger one the last group
may reach past the end, and the kernel's entry point (`modules/direct/kernel_entry/`) leaves those
work-items out.

The module depends on `backend_interface` and `target_contract`.

The tests are in `tests/backend/launch_groups/`.
