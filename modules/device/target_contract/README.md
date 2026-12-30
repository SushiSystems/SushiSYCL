# target_contract

What the compiler target of a pass must offer to kernel code, and the words it is asked in. Its
headers compile from C++17 on.

| Header | Holds |
| --- | --- |
| `is_target_intrinsics.hpp` | `is_target_intrinsics_v<Target>`, true for a type that offers all of it |
| `group_scope.hpp` | `GroupScope`: the work-group or the sub-group |
| `memory_order.hpp` | `MemoryOrder` and `MemoryScope` |
| `memory_space.hpp` | `MemorySpace`, the memory an address is in |
| `has_math.hpp` | `has_math_v<Target>`, the part of the question that concerns math |
| `atomic_access.hpp` | `AtomicAccess`, the order, the scope and the memory of an atomic operation |
| `work_item_place.hpp` | `WorkItemPlace`, the indices of a group and of a work-item in it |
| `has_half_products.hpp` | `has_half_products_v<Target>`, true for a target that multiplies fragments of matrices |
| `matrix_order.hpp` | `MatrixOrder`: by rows or by columns |
| `has_launch_place.hpp` | `has_launch_place_v<Target>`, true for a target whose device starts the kernel |
| `takes_fixed_sizes.hpp` | `takes_fixed_sizes_v<Target>`, true for a target a kernel can tell the sizes of its groups |
| `gpu_range_group.hpp` | `K_GPU_RANGE_GROUP_SIZE`, the most work-items of the groups a GPU runs a plain range in, `range_group_size()`, how many each group of a given range has, and `fills_range_groups()`, which says whether the range fills them |
| `architecture_number.hpp` | `architecture_number()`, one number for the maker and the version of a processor, and `target_architecture_v<Target>` |
| `local_alignment.hpp` | `K_DYNAMIC_LOCAL_ALIGNMENT`, the alignment of a launch's dynamic local memory |

## What a target offers

A target is a type with static functions:

- `sub_group_id()`, `sub_group_count()`, `sub_group_local_id()`, `sub_group_size()` and
  `sub_group_max_size()`, the size of a full sub-group.
- `K_RANGE_GROUP_SIZE`, how many work-items a group has that serves a plain range. The backend of
  the target reports the same number.
- `barrier(group, visibility)` and `fence(order, visibility)`.
- `select`, `reduce`, `inclusive_scan` and `exclusive_scan` over a `GroupScope`. A reduction
  combines from the first work-item to the last.
- `any` over a `GroupScope`, whether a value is true for one of its work-items.
- `dynamic_local_base()` and `static_local<Size, Alignment>()`.
- `atomic_load`, `atomic_store`, `atomic_exchange`, `atomic_compare_exchange`, `atomic_add`,
  `atomic_min`, `atomic_max`, `atomic_and`, `atomic_or` and `atomic_xor`, each with an
  `AtomicAccess`. They take integers and floating-point numbers of 4 and 8 bytes and return the
  value the object had. The bit operations take integers alone, and `atomic_add` also moves a
  pointer, by bytes.

- For `float` and `double`: the functions of `<cmath>` that SYCL has too, and `sinpi`, `cospi`,
  `sincos`, `exp10`, `pown` and `rsqrt`.
- `widen_half(bits)` and `narrow_to_half(number)`, between the bits of a 16-bit number and a
  `float`, and from a `double`, rounded once to the nearest number and to the even one of two.

- `refuse(operation)`, which ends a kernel that asks for what the device lacks and never returns.

A target whose sub-groups multiply matrices offers the parts of a product too, and
`has_half_products_v` is true for it. The two factors hold 16-bit numbers and the sum holds `float`,
each with `K_FRAGMENT_EDGE` rows and columns. A work-item keeps its part of a factor in a
`HalfFragment` and of a sum in a `SumFragment`. `load_first_factor`, `load_second_factor`,
`fill_factor`, `load_sum`, `store_sum`, `fill_sum` and `add_product` work on them for a whole
sub-group.

The kernel receives its indices as arguments. On the host the backend passes them; on a GPU the
kernel's entry point asks the target, which offers three things more there:

- `place()`, the `WorkItemPlace` of the work-item.
- `range_item()`, its number in a launch of a plain range.
- `K_MAX_KERNEL_PARAM_BYTES`, the bytes of the largest kernel object the device takes.

A target compiled for one architecture states it as `K_ARCHITECTURE`. A target without it, such as
SPIR-V, has the architecture 0.

`docs/design/DEVICE_LIBRARY/README.md` says why.

The module depends on the standard library alone.

The tests are in `tests/device/target_contract/`.
