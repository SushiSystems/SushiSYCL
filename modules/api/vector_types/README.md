# vector_types

`sycl::half`, `sycl::vec` with its swizzles, `sycl::marray` and `sycl::bit_cast`.

| Header | Holds |
| --- | --- |
| `vec.hpp`, `vec_aliases.hpp` | `sycl::vec` and its short names, such as `float4` |
| `marray.hpp`, `marray_aliases.hpp` | `sycl::marray` and its short names, such as `mfloat4` |
| `half.hpp` | `sycl::half` and `std::numeric_limits<sycl::half>` |
| `bit_cast.hpp`, `byte.hpp`, `elem.hpp`, `rounding_mode.hpp` | `sycl::bit_cast`, `sycl::byte`, `sycl::elem`, `sycl::rounding_mode` |
| `swizzle.hpp`, `vector_views.hpp` | `Swizzle`, the view of some elements, and the members that return one |
| `simple_swizzles.hpp` | The views named by letters, such as `xy()` |
| `element_names.hpp`, `vector_members.hpp` | `x()` to `sF()`, `size()`, `convert()`, `as()`, `store()` |
| `vector_features.hpp` | The members above in one base class of a vector and of a view |
| `element_operators.hpp` | Every operator, for vectors, views and math arrays |
| `element_traits.hpp`, `each_element.hpp`, `group_parts.hpp`, `element_load.hpp`, `single_element.hpp`, `convert_number.hpp` | What the headers above are built from |

A vector is aligned to its size and to 64 bytes at most, and three elements take the room of four. A
program may read an array of numbers as vectors when the array has that alignment.

A swizzle is a view. What reads it reads the vector, an assignment to it writes the vector, and it
holds no element of its own. It cannot be copied, so `auto` keeps the vector's elements only through
`sycl::vec`. An assignment between two views of one vector reads everything before it writes. A view
that shows an element twice, or one of a const vector, has no assignment.

The views named by letters exist when the program defines `SYCL_SIMPLE_SWIZZLES` before it includes
the header. Every source of a program that hands vectors to another source defines it or none does.

An operator takes two groups of the same type, or one group and a value that converts to its
elements. Between a `vec<int, 2>` and a `vec<float, 2>` there is none. A comparison of vectors gives
integers in which every bit is set for true, and one of math arrays gives `bool`.

`convert()` rounds a number as its `rounding_mode` says. A number past the range of an integer type
gives any value, as a cast in C++ does.

The module depends on `atomics`, `device_math` and `memory_spaces`. The tests are in
`tests/api/vector_types/`.
