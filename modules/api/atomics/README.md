# atomics

The memory model of SYCL as a kernel names it.

| Header | Holds |
| --- | --- |
| `memory_order.hpp` | `sycl::memory_order` and its constants |
| `memory_scope.hpp` | `sycl::memory_scope` and its constants |
| `address_space.hpp` | `sycl::access::address_space`, the memory an object is in |
| `memory_order_traits.hpp` | `sycl::memory_order_traits`, the orders of a read and a write beside one of both |
| `atomic_fence.hpp` | `sycl::atomic_fence` |
| `atomic_ref.hpp` | `sycl::atomic_ref` |
| `atomic_object.hpp`, `atomic_number.hpp`, `atomic_integer.hpp`, `atomic_pointer.hpp` | The operations of an `atomic_ref`, one class for each kind of value |

The enumerations take their numbers from `MemoryOrder`, `MemoryScope` and `MemorySpace` of
`modules/device/target_contract/`, so a cast is the whole conversion.

An `atomic_ref` takes integers and floating-point numbers of 4 and 8 bytes and pointers. Every
operation is one call of the target and takes no lock. `compare_exchange_weak` fails only when the
object has another value, as the strong form does. An integer wraps around when a sum does not fit.

The module depends on `current_target` and `target_contract`. The tests are in `tests/api/atomics/`.
