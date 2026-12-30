/**************************************************************************/
/* complex_library.hpp                                                    */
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
 * @file complex_library.hpp
 * @brief Defines what clang and the C library of Linux compute with C's complex type, for a kernel.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#if defined(__SYCL_DEVICE_ONLY__)
#include <SushiSYCL/device_math/complex_elementary_functions.hpp>
#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/complex_inverse_functions.hpp>
#include <SushiSYCL/device_math/complex_power_functions.hpp>
#include <SushiSYCL/device_math/library_definition.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>

#pragma clang diagnostic push
// C++ has no complex type of its own, and these functions are called with the one of C.
#pragma clang diagnostic ignored "-Wc99-extensions"

/// @brief Defines clang's @p name of two complex numbers as @p Function computes it.
#define SUSHISYCL_COMPLEX_OPERATION(name, Number, Function)                                        \
    SUSHISYCL_LIBRARY_FUNCTION Number _Complex name(Number a, Number b, Number c, Number d)        \
        noexcept                                                                                   \
    {                                                                                              \
        using Parts = SushiSYCL::DeviceMath::ComplexParts<Number>;                                 \
        const Parts result = SushiSYCL::DeviceMath::Function{}(Parts{a, b}, Parts{c, d});          \
        return __builtin_complex(result.real, result.imaginary);                                   \
    }

SUSHISYCL_COMPLEX_OPERATION(__muldc3, double, ComplexMultiply)
SUSHISYCL_COMPLEX_OPERATION(__mulsc3, float, ComplexMultiply)
SUSHISYCL_COMPLEX_OPERATION(__divdc3, double, ComplexDivide)
SUSHISYCL_COMPLEX_OPERATION(__divsc3, float, ComplexDivide)

#undef SUSHISYCL_COMPLEX_OPERATION

// Microsoft's library declares these names with a complex type of its own.
#if !defined(_WIN32)
/// @brief Defines the library's @p name of one complex number as @p Function computes it.
#define SUSHISYCL_COMPLEX_UNARY(name, Number, Function)                                            \
    SUSHISYCL_LIBRARY_FUNCTION Number _Complex name(Number _Complex z) noexcept                    \
    {                                                                                              \
        using Parts = SushiSYCL::DeviceMath::ComplexParts<Number>;                                 \
        const Parts result = SushiSYCL::DeviceMath::Function{}(Parts{__real__(z), __imag__(z)});   \
        return __builtin_complex(result.real, result.imaginary);                                   \
    }
/// @brief Defines the library's @p name, a number @p Function computes from @p first and @p second.
#define SUSHISYCL_COMPLEX_MEASURE(name, Number, Function, first, second)                           \
    SUSHISYCL_LIBRARY_FUNCTION Number name(Number _Complex z) noexcept                             \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(first(z), second(z));                             \
    }
/// @brief Defines the library's @p name of two complex numbers as @p Function computes it.
#define SUSHISYCL_COMPLEX_BINARY(name, Number, Function)                                           \
    SUSHISYCL_LIBRARY_FUNCTION Number _Complex name(Number _Complex x, Number _Complex y) noexcept \
    {                                                                                              \
        using Parts = SushiSYCL::DeviceMath::ComplexParts<Number>;                                 \
        const Parts result = SushiSYCL::DeviceMath::Function{}(Parts{__real__(x), __imag__(x)},    \
                                                               Parts{__real__(y), __imag__(y)});   \
        return __builtin_complex(result.real, result.imaginary);                                   \
    }
/// @brief Defines a function of one number for `double` and, with an `f` behind its name, `float`.
#define SUSHISYCL_COMPLEX_BOTH(name, Function)                                                     \
    SUSHISYCL_COMPLEX_UNARY(name, double, Function)                                                \
    SUSHISYCL_COMPLEX_UNARY(name##f, float, Function)

SUSHISYCL_COMPLEX_MEASURE(cabs, double, Hypot, __real__, __imag__)
SUSHISYCL_COMPLEX_MEASURE(cabsf, float, Hypot, __real__, __imag__)
SUSHISYCL_COMPLEX_MEASURE(carg, double, Atan2, __imag__, __real__)
SUSHISYCL_COMPLEX_MEASURE(cargf, float, Atan2, __imag__, __real__)
SUSHISYCL_COMPLEX_BINARY(cpow, double, ComplexPow)
SUSHISYCL_COMPLEX_BINARY(cpowf, float, ComplexPow)
SUSHISYCL_COMPLEX_BOTH(cacos, ComplexAcos)
SUSHISYCL_COMPLEX_BOTH(cacosh, ComplexAcosh)
SUSHISYCL_COMPLEX_BOTH(casin, ComplexAsin)
SUSHISYCL_COMPLEX_BOTH(casinh, ComplexAsinh)
SUSHISYCL_COMPLEX_BOTH(catan, ComplexAtan)
SUSHISYCL_COMPLEX_BOTH(catanh, ComplexAtanh)
SUSHISYCL_COMPLEX_BOTH(ccos, ComplexCos)
SUSHISYCL_COMPLEX_BOTH(ccosh, ComplexCosh)
SUSHISYCL_COMPLEX_BOTH(cexp, ComplexExp)
SUSHISYCL_COMPLEX_BOTH(clog, ComplexLog)
SUSHISYCL_COMPLEX_BOTH(cproj, ComplexProj)
SUSHISYCL_COMPLEX_BOTH(csin, ComplexSin)
SUSHISYCL_COMPLEX_BOTH(csinh, ComplexSinh)
SUSHISYCL_COMPLEX_BOTH(csqrt, ComplexSqrt)
SUSHISYCL_COMPLEX_BOTH(ctan, ComplexTan)
SUSHISYCL_COMPLEX_BOTH(ctanh, ComplexTanh)

#undef SUSHISYCL_COMPLEX_BOTH
#undef SUSHISYCL_COMPLEX_BINARY
#undef SUSHISYCL_COMPLEX_MEASURE
#undef SUSHISYCL_COMPLEX_UNARY
#endif
#pragma clang diagnostic pop
#endif
