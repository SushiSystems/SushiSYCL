# target_contract

What the compiler target of a pass must offer to kernel code, and the words it is asked in. Its
headers compile from C++17 on.

| Header | Holds |
| --- | --- |
| `is_target_intrinsics.hpp` | `is_target_intrinsics_v<Target>`, true for a type that offers all of it |
| `group_scope.hpp` | `GroupScope`: the work-group or the sub-group |
| `memory_order.hpp` | `MemoryOrder` and `MemoryScope` |
| `memory_space.hpp` | `MemorySpace`, the memory an address is in |
| `atomic_access.hpp` | `AtomicAccess`, the order, the scope and the memory of an atomic operation |
| `work_item_place.hpp` | `WorkItemPlace`, the indices of a group and of a work-item in it |
| `local_alignment.hpp` | `K_DYNAMIC_LOCAL_ALIGNMENT`, the alignment of a launch's dynamic local memory |

## What a target offers

A target is a type with static functions:

- `K_DEFAULT_SUB_GROUP_SIZE`, `sub_group_id()`, `sub_group_count()`, `sub_group_local_id()` and
  `sub_group_size()`.
- `K_RANGE_GROUP_SIZE`, how many work-items a group has that serves a plain range. The backend of the
  target reports the same number.
- `barrier(group, visibility)` and `fence(order, visibility)`.
- `select`, `reduce`, `inclusive_scan` and `exclusive_scan` over a `GroupScope`. A reduction
  combines from the first work-item to the last.
- `dynamic_local_base()` and `static_local<Size, Alignment>()`.
- `atomic_load`, `atomic_store`, `atomic_exchange`, `atomic_compare_exchange`, `atomic_add`,
  `atomic_min`, `atomic_max`, `atomic_and`, `atomic_or` and `atomic_xor`, each with an
  `AtomicAccess`. They take integers and floating-point numbers of 4 and 8 bytes and return the
  value the object had. The bit operations take integers alone, and `atomic_add` also moves a
  pointer, by bytes.

Its invoker calls the kernel with a `WorkItemPlace`, so a target has no function for the ids of a
work-item. `docs/design/DEVICE_LIBRARY/README.md` says why, and what joins the contract later.

The module depends on the standard library alone.

The tests are in `tests/device/target_contract/`.
