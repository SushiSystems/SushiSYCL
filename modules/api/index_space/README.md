# index_space

The index space of a SYCL kernel.

| Header | Holds |
| --- | --- |
| `range.hpp` | `sycl::range`, the size of an index space |
| `id.hpp` | `sycl::id`, the place of a work-item |
| `item.hpp` | `sycl::item`, a place together with the size of its space |
| `index_vector.hpp` | `IndexVector`, the numbers and the operators `range` and `id` share |

Every type is trivially copyable and works in a constant expression, so the tests of this module run
in the compiler. An `id` or an `item` of one dimension converts to `std::size_t` through
`SingleIndex` of `modules/direct/launch_shapes/`.

A kernel receives an `item<D, false>`, which has no offset. It converts to `item<D, true>`, the
default of the specification, whose offset is then zero.

The types of a launch with work-groups are not declared yet.

The module depends on `launch_shapes`.
