# target_contract

What the compiler target of a pass must offer to kernel code, and the words it is asked in. Its
headers compile from C++17 on.

| Header | Holds |
| --- | --- |
| `is_target_intrinsics.hpp` | `is_target_intrinsics_v<Target>`, true for a type that offers all of it |
| `group_scope.hpp` | `GroupScope`: the work-group or the sub-group |
| `memory_order.hpp` | `MemoryOrder` and `MemoryScope` |
| `work_item_place.hpp` | `WorkItemPlace`, the indices of a group and of a work-item in it |
| `local_alignment.hpp` | `K_DYNAMIC_LOCAL_ALIGNMENT`, the alignment of a launch's dynamic local memory |

## What a target offers

A target is a type with static functions:

- `K_DEFAULT_SUB_GROUP_SIZE`, `sub_group_id()`, `sub_group_count()`, `sub_group_local_id()` and
  `sub_group_size()`.
- `barrier(group, visibility)` and `fence(order, visibility)`.
- `select`, `reduce`, `inclusive_scan` and `exclusive_scan` over a `GroupScope`. A reduction
  combines from the first work-item to the last.
- `dynamic_local_base()` and `static_local<Size, Alignment>()`.

Its invoker calls the kernel with a `WorkItemPlace`, so a target has no function for the ids of a
work-item. `docs/design/DEVICE_LIBRARY/README.md` says why, and what joins the contract later.

The module depends on the standard library alone.

The tests are in `tests/device/target_contract/`.
