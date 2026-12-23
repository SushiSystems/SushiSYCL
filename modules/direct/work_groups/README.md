# work_groups

What the work-items of one group do together, for kernels launched with work-groups.

| Header | Holds |
| --- | --- |
| `group_kinds.hpp` | `WorkGroup` and `SubGroup`, empty types that name a group of the calling work-item, and the sub-group's sizes and numbers |
| `barrier.hpp` | `barrier(group)` |
| `group_algorithms.hpp` | `select`, `reduce`, `inclusive_scan`, `exclusive_scan`, `any_of` and `all_of` |
| `local_memory.hpp` | `local_memory<T>(WorkGroup())`, an object the work-group shares |

The functions are written once over `CurrentTarget`, so a new target changes nothing here. Each is a
group function: every work-item of the group calls it, in the same order. A reduction and a scan
combine from the first work-item to the last, so an operator that is associative and not commutative
gives the same result on every run.

`sycl::group` and `sycl::sub_group` reach these functions through `modules/api/group_algorithms/`.

The module depends on `current_target` and `target_contract`. The tests are in
`tests/direct/work_groups/`.
