# group_algorithms

What the work-items of a `sycl::group` or a `sycl::sub_group` do together.

| Header | Holds |
| --- | --- |
| `group_barrier.hpp` | `group_barrier` |
| `group_exchange.hpp` | `group_broadcast`, `select_from_group`, `shift_group_left`, `shift_group_right` and `permute_group_by_xor` |
| `group_predicates.hpp` | `any_of_group`, `all_of_group` and `none_of_group`, each with and without a predicate |
| `group_reductions.hpp` | `reduce_over_group`, `inclusive_scan_over_group` and `exclusive_scan_over_group`, each with and without a first value |
| `function_objects.hpp` | `plus`, `multiplies`, `bit_and`, `bit_or`, `bit_xor`, `logical_and`, `logical_or`, `minimum` and `maximum` |
| `known_identity.hpp` | `known_identity` and `has_known_identity` |
| `is_group.hpp` | `is_group`, and `GroupKindOf`, the group of the direct tier behind a SYCL type |

Every function forwards to `modules/direct/work_groups/`, which reaches the target. Shifts, permutes
and selections work over both kinds of group. The specification leaves their result open for a
work-item whose source is outside the group; here it gets its own value.

A reduction combines from the first work-item to the last, so its result does not change between
runs.

The `joint_` algorithms over a range of memory are not declared yet.

The module depends on `atomics`, `index_space`, `target_contract` and `work_groups`. The tests are
in `tests/api/group_algorithms/`.
