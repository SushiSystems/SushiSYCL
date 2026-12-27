# accessors

`sycl::accessor` and `sycl::host_accessor`.

| Header | Holds |
| --- | --- |
| `accessor.hpp` | `sycl::accessor`, for kernels and host tasks |
| `host_accessor.hpp` | `sycl::host_accessor`, for the program itself |
| `accessed_elements.hpp` | `AccessedElements`, the members both have: indices, iterators, sizes |
| `element_iterator.hpp` | `ElementIterator`, which walks a block inside a larger one |
| `accessor_arguments.hpp` | What a constructor checks and whether it needs the data |
| `accessor_properties.hpp` | `AccessorProperties`, the answer of `has_property` and `get_property` |
| `accessor_parts.hpp` | `AccessorParts`, what a queue reads from an accessor |

An accessor is trivially copyable and holds the address of the data, so a kernel uses it like a
pointer. A constructor with a handler adds the buffer to the handler's `AccessList`, to which a
`sycl::handler` converts; this module therefore needs no queue. A constructor without one makes a
placeholder, which `handler::require` gives to a command.

A host accessor waits for its data in its constructor and holds the buffer back until its last copy
is gone. A thread that waits for a command behind its own host accessor waits forever, and nothing
detects that.

An index of an accessor with an offset counts from the first element of the block, and `begin()`
stands there. An accessor over one element has no dimensions and is used as that element.

The module depends on `access_modes`, `buffers`, `exceptions`, `index_space`, `memory_spaces` and
`properties`. The tests are in `tests/api/accessors/`.
