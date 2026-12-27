/**************************************************************************/
/* library_functions.hpp                                                  */
/**************************************************************************/
/*                          This file is part of:                         */
/*                                SushiSYCL                               */
/*                https://github.com/SushiSystems/SushiSYCL               */
/*                         https://sushisystems.io                        */
/**************************************************************************/
/* Copyright (c) 2026-present Mustafa Garip & Sushi Systems               */
/*                                                                        */
/* Licensed under the Apache License, Version 2.0 (the "License"); you    */
/* may not use this file except in compliance with the License. You may   */
/* obtain a copy of the License at                                        */
/*                                                                        */
/*     https://www.apache.org/licenses/LICENSE-2.0                        */
/*                                                                        */
/* Unless required by applicable law or agreed to in writing, software    */
/* distributed under the License is distributed on an "AS IS" BASIS,      */
/* WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or        */
/* implied. See the License for the specific language governing           */
/* permissions and limitations under the License.                         */
/**************************************************************************/

/**
 * @file library_functions.hpp
 * @brief Defines the C library's math functions a GPU has no instruction for.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#if defined(__SYCL_DEVICE_ONLY__)
#include <cmath>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/choice_functions.hpp>
#include <SushiSYCL/device_math/derived_functions.hpp>
#include <SushiSYCL/device_math/output_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

// The C library of Linux declares them noexcept and that of Windows does not; clang wants the same.
#if defined(_WIN32)
#define SUSHISYCL_LIBRARY_NOEXCEPT
#else
#define SUSHISYCL_LIBRARY_NOEXCEPT noexcept
#endif

#pragma clang diagnostic push
// Microsoft's headers import these functions from a DLL, which device code does not do.
#pragma clang diagnostic ignored "-Wignored-attributes"

/// @brief Begins a definition whose calls become its body before the optimiser sees them.
#define SUSHISYCL_LIBRARY_FUNCTION extern "C" [[gnu::always_inline]] inline

/// @brief Defines the library's @p name of one number as @p Function computes it.
#define SUSHISYCL_LIBRARY_UNARY(name, Number, Function)                                            \
    SUSHISYCL_LIBRARY_FUNCTION Number name(Number x) SUSHISYCL_LIBRARY_NOEXCEPT                    \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x);                                               \
    }
/// @brief Defines the library's @p name of two numbers as @p Function computes it.
#define SUSHISYCL_LIBRARY_BINARY(name, Number, Function)                                           \
    SUSHISYCL_LIBRARY_FUNCTION Number name(Number x, Number y) SUSHISYCL_LIBRARY_NOEXCEPT          \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, y);                                            \
    }
/// @brief Defines the library's @p name, which rounds by @p Function to an integer.
#define SUSHISYCL_LIBRARY_ROUNDING(name, Number, Integer, Function)                                \
    SUSHISYCL_LIBRARY_FUNCTION Integer name(Number x) SUSHISYCL_LIBRARY_NOEXCEPT                   \
    {                                                                                              \
        return static_cast<Integer>(SushiSYCL::DeviceMath::Function{}(x));                         \
    }
/// @brief Defines a function for `double` and, with an `f` behind its name, for `float`.
#define SUSHISYCL_LIBRARY_BOTH(kind, name, Function)                                               \
    SUSHISYCL_LIBRARY_##kind(name, double, Function)                                               \
    SUSHISYCL_LIBRARY_##kind(name##f, float, Function)

SUSHISYCL_LIBRARY_BOTH(UNARY, acos, Acos)
SUSHISYCL_LIBRARY_BOTH(UNARY, acosh, Acosh)
SUSHISYCL_LIBRARY_BOTH(UNARY, asin, Asin)
SUSHISYCL_LIBRARY_BOTH(UNARY, asinh, Asinh)
SUSHISYCL_LIBRARY_BOTH(UNARY, atan, Atan)
SUSHISYCL_LIBRARY_BOTH(UNARY, atanh, Atanh)
SUSHISYCL_LIBRARY_BOTH(UNARY, cbrt, Cbrt)
SUSHISYCL_LIBRARY_BOTH(UNARY, cos, Cos)
SUSHISYCL_LIBRARY_BOTH(UNARY, cosh, Cosh)
SUSHISYCL_LIBRARY_BOTH(UNARY, erf, Erf)
SUSHISYCL_LIBRARY_BOTH(UNARY, erfc, Erfc)
SUSHISYCL_LIBRARY_BOTH(UNARY, exp, Exp)
SUSHISYCL_LIBRARY_BOTH(UNARY, exp2, Exp2)
SUSHISYCL_LIBRARY_BOTH(UNARY, expm1, Expm1)
SUSHISYCL_LIBRARY_BOTH(UNARY, lgamma, Lgamma)
SUSHISYCL_LIBRARY_BOTH(UNARY, log, Log)
SUSHISYCL_LIBRARY_BOTH(UNARY, log10, Log10)
SUSHISYCL_LIBRARY_BOTH(UNARY, log1p, Log1p)
SUSHISYCL_LIBRARY_BOTH(UNARY, log2, Log2)
SUSHISYCL_LIBRARY_BOTH(UNARY, logb, Logb)
SUSHISYCL_LIBRARY_BOTH(UNARY, sin, Sin)
SUSHISYCL_LIBRARY_BOTH(UNARY, sinh, Sinh)
SUSHISYCL_LIBRARY_BOTH(UNARY, sqrt, Sqrt)
SUSHISYCL_LIBRARY_BOTH(UNARY, tan, Tan)
SUSHISYCL_LIBRARY_BOTH(UNARY, tanh, Tanh)
SUSHISYCL_LIBRARY_BOTH(UNARY, tgamma, Tgamma)
SUSHISYCL_LIBRARY_BOTH(BINARY, atan2, Atan2)
SUSHISYCL_LIBRARY_BOTH(BINARY, fdim, Fdim)
SUSHISYCL_LIBRARY_BOTH(BINARY, fmod, Fmod)
SUSHISYCL_LIBRARY_BOTH(BINARY, nextafter, Nextafter)
SUSHISYCL_LIBRARY_BOTH(BINARY, pow, Pow)
SUSHISYCL_LIBRARY_BOTH(BINARY, remainder, Remainder)
SUSHISYCL_LIBRARY_BINARY(hypot, double, Hypot)
SUSHISYCL_LIBRARY_ROUNDING(lrint, double, long, Rint)
SUSHISYCL_LIBRARY_ROUNDING(lrintf, float, long, Rint)
SUSHISYCL_LIBRARY_ROUNDING(llrint, double, long long, Rint)
SUSHISYCL_LIBRARY_ROUNDING(llrintf, float, long long, Rint)
SUSHISYCL_LIBRARY_ROUNDING(lround, double, long, Round)
SUSHISYCL_LIBRARY_ROUNDING(lroundf, float, long, Round)
SUSHISYCL_LIBRARY_ROUNDING(llround, double, long long, Round)
SUSHISYCL_LIBRARY_ROUNDING(llroundf, float, long long, Round)

/// @brief Defines the functions of the library whose operands have several types.
/// @p f stands behind each name for `float` and is empty for `double`.
#define SUSHISYCL_LIBRARY_MIXED(Number, f)                                                         \
    SUSHISYCL_LIBRARY_FUNCTION Number fma##f(Number x, Number y, Number z)                         \
        SUSHISYCL_LIBRARY_NOEXCEPT                                                                 \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Fma{}(x, y, z);                                              \
    }                                                                                              \
    SUSHISYCL_LIBRARY_FUNCTION int ilogb##f(Number x) SUSHISYCL_LIBRARY_NOEXCEPT                   \
    {                                                                                              \
        return SushiSYCL::DeviceMath::IsNan{}(x) ? FP_ILOGBNAN                                     \
                                                 : SushiSYCL::DeviceMath::Ilogb{}(x);              \
    }                                                                                              \
    SUSHISYCL_LIBRARY_FUNCTION Number modf##f(Number x, Number* whole) SUSHISYCL_LIBRARY_NOEXCEPT  \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Modf{}(x, *whole);                                           \
    }                                                                                              \
    SUSHISYCL_LIBRARY_FUNCTION Number remquo##f(Number x, Number y,                                \
                                       int* quotient) SUSHISYCL_LIBRARY_NOEXCEPT                   \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Remquo{}(x, y, *quotient);                                   \
    }                                                                                              \
    SUSHISYCL_LIBRARY_FUNCTION Number scalbn##f(Number x, int exponent) SUSHISYCL_LIBRARY_NOEXCEPT \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Ldexp{}(x, exponent);                                        \
    }                                                                                              \
    SUSHISYCL_LIBRARY_FUNCTION Number scalbln##f(Number x, long exponent)                          \
        SUSHISYCL_LIBRARY_NOEXCEPT                                                                 \
    {                                                                                              \
        /* Past these ends every number becomes 0 or infinity. */                                  \
        return SushiSYCL::DeviceMath::Ldexp{}(                                                     \
            x, static_cast<int>(SushiSYCL::DeviceMath::Clamp{}(exponent, -4096L, 4096L)));         \
    }

SUSHISYCL_LIBRARY_MIXED(double, )
SUSHISYCL_LIBRARY_MIXED(float, f)

/// @brief Splits @p x into a fraction and a power of two.
SUSHISYCL_LIBRARY_FUNCTION double frexp(double x, int* exponent) SUSHISYCL_LIBRARY_NOEXCEPT
{
    return SushiSYCL::DeviceMath::Frexp{}(x, *exponent);
}

/// @brief Returns @p x scaled by a power of two.
SUSHISYCL_LIBRARY_FUNCTION double ldexp(double x, int exponent) SUSHISYCL_LIBRARY_NOEXCEPT
{
    return SushiSYCL::DeviceMath::Ldexp{}(x, exponent);
}

#if defined(_WIN32)
// Microsoft's headers define frexpf, hypotf, ldexpf and signbit over the names below.
SUSHISYCL_LIBRARY_BINARY(_hypotf, float, Hypot)

/// @brief Returns 1 when the sign of @p x is set.
SUSHISYCL_LIBRARY_FUNCTION int _dsign(double x)
{
    return SushiSYCL::DeviceMath::SignBit{}(x) ? 1 : 0;
}

/// @brief Returns 1 when the sign of @p x is set.
SUSHISYCL_LIBRARY_FUNCTION int _fdsign(float x)
{
    return SushiSYCL::DeviceMath::SignBit{}(x) ? 1 : 0;
}

#if defined(_HAS_CXX17) && _HAS_CXX17
/// @brief Computes the length of a vector of three numbers for `std::hypot`.
SUSHISYCL_LIBRARY_FUNCTION double __std_smf_hypot3(double x, double y, double z) noexcept
{
    return SushiSYCL::DeviceMath::Hypot{}(SushiSYCL::DeviceMath::Hypot{}(x, y), z);
}

/// @brief Computes the length of a vector of three numbers for `std::hypot`.
SUSHISYCL_LIBRARY_FUNCTION float __std_smf_hypot3f(float x, float y, float z) noexcept
{
    return SushiSYCL::DeviceMath::Hypot{}(SushiSYCL::DeviceMath::Hypot{}(x, y), z);
}
#endif
#else
SUSHISYCL_LIBRARY_BINARY(hypotf, float, Hypot)

/// @brief Splits @p x into a fraction and a power of two.
SUSHISYCL_LIBRARY_FUNCTION float frexpf(float x, int* exponent) noexcept
{
    return SushiSYCL::DeviceMath::Frexp{}(x, *exponent);
}

/// @brief Returns @p x scaled by a power of two.
SUSHISYCL_LIBRARY_FUNCTION float ldexpf(float x, int exponent) noexcept
{
    return SushiSYCL::DeviceMath::Ldexp{}(x, exponent);
}
#endif

#pragma clang diagnostic pop

#undef SUSHISYCL_LIBRARY_BOTH
#undef SUSHISYCL_LIBRARY_BINARY
#undef SUSHISYCL_LIBRARY_FUNCTION
#undef SUSHISYCL_LIBRARY_MIXED
#undef SUSHISYCL_LIBRARY_ROUNDING
#undef SUSHISYCL_LIBRARY_UNARY
#undef SUSHISYCL_LIBRARY_NOEXCEPT
#endif
