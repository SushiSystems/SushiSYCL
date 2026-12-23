# launch_shapes

The index spaces of the direct tier.

| Header | Holds |
| --- | --- |
| `range64.hpp` | `Range64<Dimensions>`, a launch without work-groups, of any size |
| `index64.hpp` | `Index64<Dimensions>`, the place of a work-item in it |
| `place_shape.hpp` | `PlaceShape`, a launch with work-groups whose kernel gets the bare `WorkItemPlace` |
| `single_index.hpp` | `SingleIndex`, which lets an index of one dimension stand for a number |

`Range64` hands its kernel an `Index64`. An index of one dimension converts to `std::uint64_t`, so
`data[index]` works; an index of two or three has no such conversion, and `index[0]` names the
slowest dimension.

`SingleIndex` is a base class: it declares the conversion as an ordinary function, and only for one
dimension. A conversion template would not take part when an index is used as an array subscript.
`modules/api/index_space/` uses it for `sycl::id` and `sycl::item`.

The module depends on `commands` and `target_contract`.
