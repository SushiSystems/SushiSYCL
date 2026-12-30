# tests/device/device_math

- `test_half.cpp`: sums, differences, products and quotients of about 15,000 pairs of 16-bit numbers
  are the numbers nearest to the results of `double`.
- `test_bit_functions.cpp`: zeros, small, common and large numbers, infinities and NaNs are
  classified, split and stepped through as the standard library does it.
- `test_target_functions.cpp`: each function of the target agrees with the one of the standard
  library that has its name, for `float`, `double` and `Half`, and `Fma` rounds once.
- `test_derived_functions.cpp`: angles in half turns, magnitudes, `Powr` and roots, with the inputs
  that have no answer.
- `test_output_functions.cpp`: both results of the functions that give two.
- `test_complex_functions.cpp`: products and quotients of complex numbers, with the results Annex G
  of C gives among infinities and with divisors whose square has no place in the type.
- `test_scaled_functions.cpp`: exponentials times a factor, also where the exponential alone is over
  the largest number.
- `test_blending_functions.cpp`: degrees, `Mix`, `Step`, `Smoothstep` and `Sign`.
- `test_integer_functions.cpp`: every pair of 8-bit numbers against arithmetic with 32 bits, and the
  ends of the larger types.
- `test_choice_functions.cpp`: `Max`, `Min`, `Clamp` and `Bitselect`.
- `compile_float_format.cpp`: the masks and exponents of each format.
- `compile_complex_library.cpp`: the device passes of the three GPU targets find every function
  `std::complex` calls, with the standard library of the platform.
- `compile_library_functions.cpp`: the device passes of the three GPU targets find every function of
  `<cmath>` that `library_functions.hpp` promises, with the standard library of the platform.
