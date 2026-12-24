# group_progress

What a kernel whose work-groups wait for each other needs from a backend. The module depends on
`backend_interface`, `device_info`, `status` and `submission`.

| Header | Holds |
| --- | --- |
| `progress_guarantee.hpp` | `ProgressGuarantee`, the three promises of C++ about threads |
| `progress_queries.hpp` | The questions what a device promises for groups, sub-groups and work-items |
| `cooperative_launch.hpp` | `CooperativeLaunchCapability`, which runs all groups of a launch at once |
| `cooperative_launch_commands.hpp` | `CooperativeLaunchCommand`, by which a queue gives such a launch |

A promise holds for every launch of the device. A cooperative launch gives more: all its groups
start and go on, as long as there are no more of them than `most_groups` returns.

| Backend | Groups | Sub-groups | Work-items | Cooperative launches |
| --- | --- | --- | --- | --- |
| `host` | Parallel | Weakly parallel | Weakly parallel | One thread per group |
| `cuda`, `hip` | Weakly parallel | Weakly parallel | Weakly parallel | Where the driver has them |
| `level_zero` | Parallel | Concurrent | Weakly parallel | Where the engines have them |

A backend that answers no question promises nothing beyond the weakest.

The tests are in `tests/runtime/group_progress/`.
