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
- `test_complex_functions.cpp`: the conjugate, the projection, and products and quotients of complex
  numbers, with the results Annex G of C gives among infinities and with divisors whose square has
  no place in the type.
- `test_complex_elementary_functions.cpp`, `test_complex_inverse_functions.cpp` and
  `test_complex_power_functions.cpp`: each function of one complex number returns what the host's
  library computes with `double`, at 64 numbers in the four quadrants. Numbers near the ends of
  `float`, on the cuts and among infinities have values of their own. `complex_expectations.hpp`
  compares both parts and their signs.
- `test_scaled_functions.cpp`: exponentials times a factor, also where the exponential alone is over
  the largest number.
- `test_blending_functions.cpp`: degrees, `Mix`, `Step`, `Smoothstep` and `Sign`.
- `test_integer_functions.cpp`: every pair of 8-bit numbers against arithmetic with 32 bits, and the
  ends of the larger types.
- `test_choice_functions.cpp`: `Max`, `Min`, `Clamp` and `Bitselect`.
- `compile_float_format.cpp`: the masks and exponents of each format.
- `compile_complex_library.cpp`: the device passes of the three GPU targets accept every function of
  `std::complex`, with the standard library of the platform. A pass that only checks a source does
  not see a call without a definition; `tests/umbrella/spec_headers/` compiles the same calls to the
  end. The names of the C library, such as `cexpf`, are defined and compiled on Linux only.
- `compile_microsoft_complex_library.cpp`: the exponentials for Microsoft's library agree with the
  declarations of its `<complex>`.
- `compile_library_definition.cpp`: a definition that begins with `SUSHISYCL_LIBRARY_FUNCTION` fits
  a declaration of the C library.
- `compile_library_functions.cpp`: the device passes of the three GPU targets find every function of
  `<cmath>` that `library_functions.hpp` promises, with the standard library of the platform.
