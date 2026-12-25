# index_space

The index space of a SYCL kernel.

| Header | Holds |
| --- | --- |
| `range.hpp` | `sycl::range`, the size of an index space |
| `id.hpp` | `sycl::id`, the place of a work-item |
| `item.hpp` | `sycl::item`, a place together with the size of its space |
| `nd_range.hpp` | `sycl::nd_range`, the size of an index space and of its work-groups |
| `nd_item.hpp` | `sycl::nd_item`, a place in a work-group and in the whole space |
| `group.hpp`, `sub_group.hpp` | `sycl::group` and `sycl::sub_group`, the two groups of a work-item; `this_work_item::get_sub_group`, from the oneAPI extension for free function queries |
| `device_event.hpp` | `sycl::device_event`, the end of a copy a group began |
| `group_copy.hpp` | `copy_part()`, what one work-item does of such a copy |
| `uniform_range.hpp` | `uniform_range()`, a range with the same size in each dimension |
| `contiguous_block.hpp` | `is_contiguous_block()`, whether a block inside a larger one has no gaps |
| `linear_index.hpp` | `linear_index()`, the number of a place within its range |
| `index_vector.hpp` | `IndexVector`, the numbers and the operators `range` and `id` share |

Every type but `sub_group` is trivially copyable and works in a constant expression, so its tests
run in the compiler. A `sub_group` holds nothing: it asks the target, through `SubGroup` of
`modules/direct/work_groups/`. An `id` or an `item` of one dimension converts to `std::size_t`
through `SingleIndex` of `modules/direct/launch_shapes/`.

A kernel receives an `item<D, false>`, which has no offset. It converts to `item<D, true>`, the
default of the specification, whose offset is then zero.

`async_work_group_copy` lets every work-item copy its part at once, and `wait_for` is a barrier of
the group. The deprecated offset of `nd_range` is not declared.

The module depends on `atomics`, `launch_shapes` and `work_groups`.
