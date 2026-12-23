# math

SYCL's math functions for one number, a `vec`, a `marray` and a swizzle.

| Header | Holds |
| --- | --- |
| `math_functions.hpp` | `sycl::acos` to `sycl::trunc`, for `float`, `double` and `half` |
| `fast_functions.hpp` | `sycl::native`, for `float` |
| `integer_functions.hpp` | `sycl::abs`, `sycl::clz`, `sycl::mul_hi` and the other integer functions |
| `common_functions.hpp` | `sycl::max`, `sycl::min`, `sycl::clamp`, `sycl::mix`, `sycl::sign` and the like |
| `geometric_functions.hpp`, `vector_length.hpp` | `sycl::dot`, `sycl::cross`, `sycl::length`, `sycl::normalize` |
| `relational_functions.hpp` | `sycl::isnan`, `sycl::isless`, `sycl::any`, `sycl::select`, `sycl::bitselect` |
| `operand_values.hpp`, `apply_to_operands.hpp` | Which operands go together, and the loop over their elements |

The functions themselves are in `modules/device/device_math/`. This module gives them their names
and types and applies them to each element. The functions of `sycl::native` compute what those of
`sycl` do.

A function of one number is a template with nothing to choose, so a program that includes the header
compiles only the functions it calls. A number of another type converts as it does for an overloaded
function: `sycl::sqrt(2)` names no type and is refused.

`sycl::length`, `sycl::distance` and `sycl::normalize` take vectors whose squares are too large or
too small for the type: they divide by a power of two first. `sycl::fast_length` and its siblings do
not.

In a vector the first bit of an element says whether `sycl::any`, `sycl::all` and `sycl::select` take
it for true; in a math array of `bool` its value does.

The module depends on `atomics`, `device_math`, `memory_spaces` and `vector_types`. The tests are in
`tests/api/math/`.
