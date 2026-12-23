# atomics

The memory model of SYCL as a kernel names it.

| Header | Holds |
| --- | --- |
| `memory_order.hpp` | `sycl::memory_order` and its constants |
| `memory_scope.hpp` | `sycl::memory_scope` and its constants |
| `atomic_fence.hpp` | `sycl::atomic_fence` |

The enumerations take their numbers from `MemoryOrder` and `MemoryScope` of
`modules/device/target_contract/`, so a cast is the whole conversion.

`sycl::atomic_ref` is not declared yet.

The module depends on `current_target` and `target_contract`. The tests are in `tests/api/atomics/`.
