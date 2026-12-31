# item_shapes

The shapes of the SYCL launches: how `launch` of the direct tier turns a range of SYCL into sizes
and a place into the index a kernel receives.

| Header | Holds |
| --- | --- |
| `item_shape.hpp` | `ItemShape`, for a `sycl::range`; the kernel gets a `sycl::item` |
| `nd_item_shape.hpp` | `NdItemShape`, for a `sycl::nd_range`; the kernel gets a `sycl::nd_item` |
| `single_task_shape.hpp` | `SingleTaskShape`, for `single_task`; the kernel gets nothing |
| `work_size_of.hpp` | `work_size_of()`, a range of SYCL as the size of a launch |
| `range_of.hpp` | `range_of<Dimensions>()`, the size of a launch as a range of SYCL |

`NdItemShape` gives a kernel that fixes the size of its groups (`KernelNeeds`) that size as a
constant, so `get_local_range` reads nothing.

Each models `is_launch_shape_v` of `modules/direct/commands/`. An `item` converts to an `id` and, in
one dimension, to a number, so a kernel may take any of the three.

The module depends on `commands`, `index_space` and `target_contract`. The tests are in
`tests/api/item_shapes/`.
