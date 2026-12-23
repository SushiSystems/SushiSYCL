# access_modes

How a program says what an accessor may do, and the declarations of the accessors.

| Header | Holds |
| --- | --- |
| `access_mode.hpp` | `sycl::access_mode` and `access::mode`, and which of them read and write |
| `access_target.hpp` | `sycl::target`, `access::target` and `access::placeholder` |
| `access_tags.hpp` | The tags from `read_only` to `read_write_host_task`, each an `AccessTag` |
| `no_init.hpp` | `property::no_init` and `no_init` |
| `accessor_declarations.hpp` | `accessor` and `host_accessor`, declared with their default arguments |

`sycl::buffer` returns accessors, and an accessor names a buffer. Both know each other through
`accessor_declarations.hpp`, so neither header includes the other. The modes and
targets SYCL 2020 deprecated, such as those for local memory and for discarding data, are not
declared.

The module depends on `properties`. The tests are in `tests/api/access_modes/`.
