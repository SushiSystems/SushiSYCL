# forward_progress

How surely the parts of a launch go on while others wait for them, and kernels whose work-groups
wait for each other. The names are in `sycl::ext::oneapi::experimental`.

| Header | Holds |
| --- | --- |
| `forward_progress_guarantee.hpp` | `forward_progress_guarantee`: `concurrent`, `parallel`, `weakly_parallel` |
| `execution_scope.hpp` | `execution_scope`: `work_item`, `sub_group`, `work_group`, `root_group` |
| `progress_descriptors.hpp` | `info::device::work_group_progress_capabilities<scope>` and its two siblings |
| `progress_properties.hpp` | `work_group_progress`, `sub_group_progress`, `work_item_progress` |
| `use_root_sync.hpp` | `use_root_sync`, the property of a kernel whose groups wait for each other |
| `kernel_queue_queries.hpp` | `info::kernel_queue_specific::max_num_work_groups`, which `kernel::ext_oneapi_get_info` answers |
| `progress_rules.hpp` | How the promises of nested scopes combine |
| `forward_progress.hpp` | The first four, and the macro `SYCL_EXT_ONEAPI_FORWARD_PROGRESS`, which is 1 |

A backend says what it promises for each scope relative to the one around it
(`modules/runtime/group_progress/`). Relative to a broader scope the weakest promise on the way
counts, so work-items of a device whose work-groups promise nothing promise nothing at
`root_group`.

```cpp
struct TakesTickets
{
        void operator()(sycl::nd_item<1> item) const;

        auto get(sycl::ext::oneapi::experimental::properties_tag) const
        {
            namespace experimental = sycl::ext::oneapi::experimental;
            return experimental::properties{experimental::use_root_sync};
        }
};
```

| At the launch | Throws |
| --- | --- |
| The device promises less progress than a property asks for | `errc::feature_not_supported` |
| `use_root_sync` on a device that cannot run all groups at once | `errc::kernel_not_supported` |
| `use_root_sync` with more groups than run at once, or over a `range` | `errc::nd_range` |

`max_num_work_groups` is the number a launch with `use_root_sync` may have, for a size of the groups
and of their dynamic local memory. It is 0 where the device cannot run the kernel so. A kernel
without `use_root_sync` gets the same number, though it may be launched with more.

A progress property describes what every launch of the device gives, so it does not make a launch
cooperative; `use_root_sync` does. The class `root_group` and its barrier are left out, and the
macro `SYCL_EXT_ONEAPI_ROOT_GROUP` is not defined.

The module depends on `commands`, `devices`, `exceptions`, `index_space`, `item_shapes`,
`kernel_bundles`, `property_lists`, `queues` and `status`. The tests are in
`tests/extension/forward_progress/`.
