# tests/api/usm_allocation

- `test_device_allocation.cpp`, `test_host_allocation.cpp`, `test_shared_allocation.cpp`,
  `test_kind_allocation.cpp`: each form of the calls gives aligned memory of its kind.
- `test_allocation_request.cpp`: what an allocation that cannot be made returns or throws.
- `test_usm_pointers.cpp`, `test_usm_access.cpp`: looking a pointer up and freeing it.
- `test_usm_allocator.cpp`: a `std::vector` in shared memory.
- `compile_alloc.cpp`: the kinds differ.

| Helper | Holds |
| --- | --- |
| `expected_allocation.hpp` | The check of one allocation, which it frees |
