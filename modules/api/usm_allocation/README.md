# usm_allocation

The functions that allocate, free and look up unified shared memory.

| Header | Holds |
| --- | --- |
| `device_allocation.hpp`, `host_allocation.hpp`, `shared_allocation.hpp` | `malloc_device`, `malloc_host`, `malloc_shared` and their aligned forms |
| `kind_allocation.hpp` | `malloc` and `aligned_alloc`, which take the kind as an argument |
| `usm_pointers.hpp` | `free`, `get_pointer_type` and `get_pointer_device` |
| `usm_allocator.hpp` | `usm_allocator`, for containers |
| `alloc.hpp` | `sycl::usm::alloc`, the kinds |
| `allocation_request.hpp` | `allocate` and `allocate_array`, the one path every form takes |
| `usm_access.hpp` | The exported functions |

An allocation that cannot be made returns a null pointer, as the specification asks: no memory, an
alignment that is no power of two, or a size that overflows. Only a kind that does not exist throws.
`usm_allocator` throws `errc::memory_allocation`, since a container needs an exception.

On an NVIDIA GPU under Windows the host reads and writes shared memory only while no kernel of the
program runs, in any queue. Otherwise the program ends with an access error
(`docs/design/BACKENDS/README.md`, "cuda").

A pointer into the middle of an allocation is recognised by the look-ups. `free` takes the start of
one, and ignores a null pointer.

The module depends on `devices`, `exceptions`, `properties`, `queues`, `status` and `version`, and its
source on `backend_interface`, `library_boundary`, `runtime_root` and `usm`.
