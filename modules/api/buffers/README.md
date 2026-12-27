# buffers

`sycl::buffer`, and what a command knows of the buffers it uses.

| Header | Holds |
| --- | --- |
| `buffer.hpp` | `sycl::buffer`, with sub-buffers, `reinterpret` and the final data |
| `buffer_allocator.hpp` | `sycl::buffer_allocator` |
| `buffer_properties.hpp` | `property::buffer::use_host_ptr`, `use_mutex` and `context_bound` |
| `buffer_part.hpp` | `BufferPart`, the bytes one `sycl::buffer` shows, and `StandIn`, whose address a placeholder holds |
| `buffer_owner.hpp`, `buffer_share.hpp` | `BufferOwner`, which ends a buffer, and `BufferShare`, which keeps one |
| `buffer_plan.hpp` | `BufferPlan`, which turns the arguments of a constructor into a request |
| `owned_request.hpp` | `OwnedRequest`, which destroys the callbacks of a request nobody took |
| `host_memory.hpp` | `HostMemory`, the host's copy, made with the allocator of the program |
| `host_mutex.hpp` | The callbacks for the mutex of `use_mutex` |
| `data_destination.hpp` | One type for each place the final data can go to |
| `access_kind.hpp` | `AccessKind`, what a mode and a target ask of a buffer |
| `access_list.hpp` | `AccessList`, the buffers one command group uses |
| `shared_buffer_access.hpp` | The exported functions behind them |

## Where the data is

A buffer over a pointer uses that memory as the host's copy and leaves the data there when it ends. A
buffer over a `const` pointer reads that memory and never writes it. A buffer from a range alone
allocates its copy on the host when the host first needs one. Iterators are copied from at once.

Copies of a `sycl::buffer` and its sub-buffers share one `BufferOwner`. When the last one goes, the
data is handed over if it was ever written. That waits for the last writer; without a destination
nothing waits.

With `property::buffer::use_mutex` the program may use that memory while the buffer lives. Whoever
locks the mutex finds the data there and may change it. The mutex outlives the buffer and its
accessors, and a thread that holds it gives no command that uses the buffer.

## Placeholders

An accessor made without a handler has no address yet. It holds the address of a `StandIn` of its
`BufferPart` twice, side by side. `AccessList::replace_stand_ins` searches a kernel object for the
two equal words and puts the address of the data into the first. It finds a placeholder that the
function object holds itself, and none behind a pointer, such as in a `std::function`.

The members SYCL 2020 deprecated are not declared: the old names of `size` and `byte_size`, and
`get_access` without a handler.

The module depends on `access_modes`, `buffer_requests`, `device_copyable`, `devices`,
`event_tickets`, `exceptions`, `index_space`, `properties`, `status` and `version`, and its source
on `library_boundary`, `logging`, `shared_buffer` and `shared_queue`. The tests are in
`tests/api/buffers/`.
