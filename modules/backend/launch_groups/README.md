# launch_groups

An internal header-only module: the groups a GPU runs a launch in. A GPU launches groups and knows
no plain range.

| Name | Does |
| --- | --- |
| `LaunchGroups` | Holds the number of groups and the size of one, per dimension |
| `launch_groups()` | Returns the groups of a launch: the caller's own, or full groups of `K_GPU_RANGE_GROUP_SIZE` work-items in one dimension that cover a plain range |
| `GridLimits`, `is_within()` | Hold how many groups and work-items one launch of a device takes, and say whether the groups fit |
| `fitting_groups()` | Returns the groups as they are, or all of them in the last dimension when they fit there alone, or nothing |

A plain range smaller than one group runs in one group of its size. In a larger one the last group
may reach past the end, and the kernel's entry point (`modules/direct/kernel_entry/`) leaves those
work-items out.

CUDA takes 65,535 groups in each of the two slow dimensions and 2,147,483,647 in the last one. So a
launch of 100,000 by 1 groups goes to the driver as 100,000 groups of the last dimension, and the
entry point turns the number of a group back into its indices.

The module depends on `backend_interface` and `target_contract`.

The tests are in `tests/backend/launch_groups/`.
