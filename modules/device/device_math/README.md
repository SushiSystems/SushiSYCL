# device_math

The functions of SYCL's math over one number, written once for every target. Its headers compile
from C++17 on and need no vector type; `modules/api/math/` applies them to `vec` and `marray`.

| Header | Holds |
| --- | --- |
| `half.hpp` | `Half`, a number of 16 bits. It lives in `SushiSYCL::Binary16`, apart from the functions, so a program's unqualified call with a `sycl::half` finds none of them |
| `float_format.hpp` | `FloatFormat`, the masks of each format, `WideOf`, `bits_of()` and `number_of()` |
| `target_functions.hpp` | One object for each function the target computes, such as `Exp`, and `Fma` |
| `derived_functions.hpp` | What is computed from those: `Acospi`, `Tanpi`, `Powr`, `Rootn`, `Maxmag` |
| `output_functions.hpp` | The functions with a second result: `Fract`, `Frexp`, `LgammaR`, `Modf`, `Remquo`, `Sincos` |
| `bit_functions.hpp` | The questions about a number, `Nextafter`, `Ilogb`, `Logb` and `QuietNan` |
| `blending_functions.hpp` | `Degrees`, `Radians`, `Mix`, `Step`, `Smoothstep`, `Sign` |
| `choice_functions.hpp` | `Max`, `Min`, `Clamp`, `Bitselect` |
| `integer_functions.hpp` | The integer functions, and `IntegerLike` and `ProductOf`, the integers they need |

Each function is a struct without members whose call operator takes `float`, `double` or `Half`, or
an integer. So it can be handed to a loop over the elements of a vector, and a new function is one
new struct.

`Half` holds 16 bits and computes in `float`: a sum, product or quotient of two of them is rounded
once, since `float` has more than twice their bits. The target turns the bits into a `float` and
back. A function of a `Half` is computed as one of a `float` and rounded.

The questions about a number read its bits, so `-ffast-math` does not change their answers. What
reads bits or computes with integers alone runs in the compiler too.

`Clamp` of no number returns the lower end. `Rootn` corrects the power it starts from by one step of
Newton's method, because 1 divided by the degree is rounded and the error grows with the number.

The module depends on `current_target`. The tests are in `tests/device/device_math/`.
