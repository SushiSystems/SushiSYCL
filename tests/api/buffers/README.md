# tests/api/buffers

- `test_buffer/test_construction.cpp`: what a buffer holds from the start, for each constructor, and
  whose memory it uses.
- `test_buffer/test_final_data.cpp`: where the data goes at the end, and when it goes nowhere.
- `test_buffer/test_parts.cpp`: sub-buffers and `reinterpret`, and what they refuse.
- `test_access_list.cpp`: the address of a part, and the search for stand-ins in an object.
- `test_buffer_part.cpp`, `test_buffer_owner.cpp`, `test_buffer_share.cpp`: who keeps a buffer.
- `test_buffer_plan.cpp`, `test_host_memory.cpp`: when the allocator of the program is asked.
- `test_host_mutex.cpp`: the callbacks lock and unlock the mutex of the program.
- `test_data_destination.cpp`: the places for the final data.
- `test_owned_request.cpp`, `test_shared_buffer_access.cpp`: who destroys the callbacks, and the
  exported functions.
- `compile_access_kind.cpp`, `compile_buffer_allocator.cpp`, `compile_buffer_properties.cpp`: values
  and traits.

| Helper | Holds |
| --- | --- |
| `counting_allocator.hpp` | An allocator that counts elements |
| `plain_request.hpp` | A request for a buffer over the memory of a test |

Kernels with buffers are in `tests/api/queues/`.
