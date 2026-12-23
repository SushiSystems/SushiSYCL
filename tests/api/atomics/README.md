# tests/api/atomics

- `compile_memory_order.cpp`, `compile_memory_scope.cpp`, `compile_address_space.cpp`: every name of SYCL casts to the name of
  the target contract that means the same.
- `compile_atomic_fence.cpp`: the fence takes the two enumerations.
- `compile_memory_order_traits.cpp`: the orders of a read and a write beside one of both.
- `compile_atomic_ref.cpp`: the types and constants of a reference.
- `test_atomic_object.cpp`: reads, writes and exchanges of six kinds of number and a pointer.
- `test_atomic_number.cpp`, `test_atomic_integer.cpp`, `test_atomic_pointer.cpp`: what each kind adds
  to those, and that an integer wraps around.

That no thread's change is lost is tested below, in `tests/device/target_host/`.

| Helper | Holds |
| --- | --- |
| `plain_atomic.hpp` | `PlainAtomic<T>`, a relaxed reference to memory of the device |
