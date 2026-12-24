# property_lists

The lists of properties that oneAPI extensions take, `sycl::ext::oneapi::experimental::properties`.
Every property of a list is known at compile time and is a part of the list's type, so a list costs
a kernel nothing. Its headers compile from C++17 on and need the standard library alone.

| Header | Holds |
| --- | --- |
| `properties.hpp` | `properties`, `empty_properties_t` and `is_property_list` |
| `property_value.hpp` | `property_value`, the value of one property, and `is_property_value` |
| `property_order.hpp` | `property_order(name)`, the number a list sorts its properties by |
| `sorted_values.hpp` | The sorted types behind a list |

Two lists of the same properties are one type, in whatever order they were written. A list with one
property twice does not compile.

An extension adds a property with a key and a variable. The key's `K_ORDER` comes from its name, so
the lists need no change:

```cpp
struct sub_group_size_key
{
        static constexpr std::uint64_t K_ORDER = SushiSYCL::Extension::property_order("sub_group_size");
        template <std::uint32_t Size>
        using value_t = property_value<sub_group_size_key, std::integral_constant<std::uint32_t, Size>>;
};
```

The specification also has properties whose values are given at run time. No property of SushiSYCL
is one, a list refuses such a value, and `SYCL_EXT_ONEAPI_PROPERTIES` is not defined.

The tests are in `tests/extension/property_lists/`.
