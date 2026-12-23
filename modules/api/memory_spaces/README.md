# memory_spaces

Local memory in SYCL kernels, and the pointers that say which memory they point to.

| Header | Holds |
| --- | --- |
| `local_accessor.hpp` | `sycl::local_accessor`, local memory a command group asks for |
| `group_local_memory.hpp` | `group_local_memory` and `group_local_memory_for_overwrite`, from the oneAPI extension for local memory |
| `multi_ptr.hpp` | `sycl::multi_ptr`, its shorter names such as `local_ptr`, and `address_space_cast` |
| `multi_ptr_declaration.hpp` | The declaration alone, for headers that only name the pointer |
| `decorated.hpp` | `access::decorated` |
| `element_slice.hpp` | `ElementSlice`, which gives an accessor of several dimensions one index at a time |
| `local_memory_plan.hpp` | `LocalMemoryPlan`, which gives each accessor of a command its place in local memory |

A `local_accessor` is an offset into the memory each work-group gets at launch. Its constructor takes
the offset from a `LocalMemoryPlan`. A `sycl::handler` holds one and converts to it, so this module
needs no queue.

Every target the library plans reaches all memory through plain pointers. A `multi_ptr` is therefore
a plain pointer with the memory in its type, and `address_space_cast` trusts its caller.

The prefetch of a `multi_ptr` is not declared yet.

The module depends on `atomics`, `current_target`, `index_space`, `properties`, `target_contract` and
`work_groups`. The tests are in `tests/api/memory_spaces/`.
