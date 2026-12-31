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
| `complex_functions.hpp` | `ComplexParts`, `ComplexConj`, `ComplexProj`, `ComplexMultiply` and `ComplexDivide` |
| `complex_elementary_functions.hpp` | `ComplexExp` and the trigonometric and hyperbolic functions, such as `ComplexSin` and `ComplexTanh` |
| `complex_inverse_functions.hpp` | The inverses of the trigonometric and hyperbolic ones, such as `ComplexAsin` and `ComplexAtanh` |
| `complex_power_functions.hpp` | `ComplexLog`, `ComplexPow` and `ComplexSqrt` |
| `scaled_functions.hpp` | `ScaledExp`, `ScaledCosh`, `ScaledSinh`: an exponential times a factor, which may fit where the exponential does not |
| `complex_library.hpp` | The names under which clang and the C library of Linux compute with complex numbers, such as `__mulsc3` and `cexpf`, for the kernels of a GPU |
| `microsoft_complex_library.hpp` | The exponentials Microsoft's `<complex>` calls, for the kernels of a GPU |
| `library_definition.hpp` | `SUSHISYCL_LIBRARY_FUNCTION`, with which each definition of a library name begins |
| `library_functions.hpp` | The names of `<cmath>`, such as `sin` and `powf`, for the kernels of a GPU |

Each function is a struct without members. Its call operator takes `float`, `double` or `Half`, an
integer, or, in the headers of complex numbers, `ComplexParts` of `float` or `double`. So it can be
handed to a loop over the elements of a vector, and a new function is one new struct.

`Half` holds 16 bits and computes in `float`: a sum, product or quotient of two of them is rounded
once, since `float` has more than twice their bits. The target turns the bits into a `float` and
back. A function of a `Half` is computed as one of a `float` and rounded.

The questions about a number read its bits, so `-ffast-math` does not change their answers. `IsNan`
of a `float` compares the number with itself where the compiler counts on NaNs, since a GPU compares
more `float`s than integers at a time. What reads bits or computes with integers alone runs in the
compiler too.

`Clamp` of no number returns the lower end. `Rootn` corrects the power it starts from by one step of
Newton's method, because 1 divided by the degree is rounded and the error grows with the number.

`library_functions.hpp` lets a kernel call the math functions of `<cmath>` for `float` and `double`:
`std::sin` then returns what `sycl::sin` returns. The device pass keeps each call of such a name
(`docs/design/COMPILATION/CODE_GENERATION.md`), and the header defines the name over the structs
above. It holds the functions a GPU has no instruction for and `sqrt` and `fma`, whose calls the pass
keeps too; `floor`, `fabs`, `fmax` and the like need no definition. On Windows it also defines the
functions through which Microsoft's headers compute `hypot` and `signbit`. Functions of
`long double` and the special functions of C++17, such as `std::beta`, are not defined, and a kernel
that calls one does not compile.

The complex functions give the results Annex G of C lists for infinities and for no number. An
infinite operand makes a product infinite, and the exponential of a real number stays real where it
overflows.

`complex_library.hpp` and `microsoft_complex_library.hpp` let a kernel compute with
`std::complex<float>` and `std::complex<double>`. GCC's library leaves a product and a quotient to
clang, which calls `__mulsc3`, `__divsc3` and their forms for `double`, and takes the other functions
from the C library. Microsoft's computes them with its own templates over `_Exp`, `_Cosh` and
`_Sinh`, each with a factor, so its results among infinities are its own and not those of Annex G.
`<sycl/sycl.hpp>` includes the three headers of library names; they are empty outside a device pass.

The module depends on `current_target`. The tests are in `tests/device/device_math/`.
