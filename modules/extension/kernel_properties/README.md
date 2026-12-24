# kernel_properties

The properties a kernel type states about itself, from the oneAPI extension of that name. The names
are in `sycl::ext::oneapi::experimental`.

| Header | Holds |
| --- | --- |
| `embedded_properties.hpp` | `properties_tag`, and what a kernel with `get(properties_tag)` asks of its launch |
| `work_group_size.hpp` | `work_group_size`, `work_group_size_hint`, `max_work_group_size` and `max_linear_work_group_size` |
| `sub_group_size.hpp` | `sub_group_size` |
| `device_has.hpp` | `device_has` |
| `work_item_counts.hpp` | `WorkItemCounts`, one number per dimension of a work-group |

```cpp
struct Blur
{
        void operator()(sycl::nd_item<2> item) const;

        auto get(sycl::ext::oneapi::experimental::properties_tag) const
        {
            namespace experimental = sycl::ext::oneapi::experimental;
            return experimental::properties{experimental::work_group_size<8, 32>,
                                            experimental::sub_group_size<32>};
        }
};
```

Every property adds its part to `GroupNeeds` or `DeviceNeeds` of `modules/direct/commands/` with a
static function `ask`, and the launch reads those. A new property needs no change here: it is a key,
a value with `ask` and a variable.

| Property | At the launch |
| --- | --- |
| `work_group_size` | Another size throws `errc::nd_range`; the size is a constant in the kernel and reaches the GPU's compiler |
| `max_work_group_size`, `max_linear_work_group_size` | A larger group throws `errc::nd_range`, on every backend |
| `work_group_size_hint` | Nothing |
| `sub_group_size` | A device without the size throws `errc::kernel_not_supported`; Intel's compiler gets the size |
| `device_has` | A device without one of the aspects throws `errc::kernel_not_supported` |

The sizes of work-groups count for a launch over an `nd_range`. A kernel over a `range` cannot see
its groups, so there they have no effect.

`SYCL_EXT_ONEAPI_KERNEL_PROPERTIES` is not defined, since two parts of the extension are missing:
the macro that gives a property to a function, and `info::kernel::attributes`.

The module depends on `commands`, `devices` and `property_lists`. The tests are in
`tests/extension/kernel_properties/`.
