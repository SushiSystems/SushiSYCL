# buffer_requests

The plain structs in which a program and the library talk about buffers.

| Header | Holds |
| --- | --- |
| `buffer_request.hpp` | `BufferRequest`: the size of a buffer, where its data is and where it goes |
| `host_memory_callbacks.hpp` | `HostMemoryCallbacks`, the program's object that allocates the host's copy |
| `host_mutex_callbacks.hpp` | `HostMutexCallbacks`, the program's mutex that guards the host's copy |
| `final_data_callbacks.hpp` | `FinalDataCallbacks`, the program's object that takes the data at the end |
| `buffer_access.hpp` | `BufferAccess`: which bytes a command uses, where, and whether it writes |

They have standard layout, for the reason `modules/api/event_tickets/` gives. An object behind
callbacks belongs to the library once the call that hands it over has succeeded, and the library
calls `destroy` once. A mutex stays the program's. No callback lets an exception out.

The module depends on `status`. The tests are in `tests/api/buffer_requests/`.
