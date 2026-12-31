# group_algorithms

What the work-items of a `sycl::group` or a `sycl::sub_group` do together.

| Header | Holds |
| --- | --- |
| `group_barrier.hpp` | `group_barrier` |
| `group_exchange.hpp` | `group_broadcast`, `select_from_group`, `shift_group_left`, `shift_group_right` and `permute_group_by_xor` |
| `group_predicates.hpp` | `any_of_group`, `all_of_group` and `none_of_group`, each with and without a predicate |
| `group_reductions.hpp` | `reduce_over_group`, `inclusive_scan_over_group` and `exclusive_scan_over_group`, each with and without a first value |
| `joint_predicates.hpp` | `joint_any_of`, `joint_all_of` and `joint_none_of` over an array |
| `joint_reductions.hpp` | `joint_reduce`, `joint_inclusive_scan` and `joint_exclusive_scan` over an array, each with and without a first value |
| `joint_slice.hpp` | `joint_slice()`, the elements of an array one work-item works on |
| `function_objects.hpp` | `plus`, `multiplies`, `bit_and`, `bit_or`, `bit_xor`, `logical_and`, `logical_or`, `minimum` and `maximum` |
| `known_identity.hpp` | `known_identity` and `has_known_identity` |
| `is_group.hpp` | `is_group`, and `GroupKindOf`, the group of the direct tier behind a SYCL type |

Every function forwards to `modules/direct/work_groups/`, which reaches the target. Shifts, permutes
and selections work over both kinds of group. A work-item whose source is outside the group gets an
unspecified value, as the specification allows, and no source is compared with the size of the group.

A reduction combines from the first work-item to the last, so its result does not change between
runs.

A `joint_` algorithm gives each work-item consecutive elements of the array, in the order of the
work-items. It starts from the identity of its operator, so the operator needs one that is known.
A scan may write over its input.

The module depends on `atomics`, `device_math`, `index_space`, `target_contract` and `work_groups`.
The tests are in `tests/api/group_algorithms/`.
