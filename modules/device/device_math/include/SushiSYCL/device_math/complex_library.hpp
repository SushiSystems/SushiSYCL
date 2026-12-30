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
 * @brief Defines what clang and Microsoft's `<complex>` call to compute with complex numbers.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#if defined(__SYCL_DEVICE_ONLY__)
#include <cmath>

#include <SushiSYCL/device_math/complex_functions.hpp>
#include <SushiSYCL/device_math/scaled_functions.hpp>

#pragma clang diagnostic push
// C++ has no complex type of its own, and these functions are called with the one of C.
#pragma clang diagnostic ignored "-Wc99-extensions"

/// @brief Defines clang's @p name of two complex numbers as @p Function computes it.
#define SUSHISYCL_COMPLEX_FUNCTION(name, Number, Function)                                         \
    extern "C" inline Number _Complex name(Number a, Number b, Number c, Number d) noexcept        \
    {                                                                                              \
        using Parts = SushiSYCL::DeviceMath::ComplexParts<Number>;                                 \
        const Parts result = SushiSYCL::DeviceMath::Function{}(Parts{a, b}, Parts{c, d});          \
        return __builtin_complex(result.real, result.imaginary);                                   \
    }

SUSHISYCL_COMPLEX_FUNCTION(__muldc3, double, ComplexMultiply)
SUSHISYCL_COMPLEX_FUNCTION(__mulsc3, float, ComplexMultiply)
SUSHISYCL_COMPLEX_FUNCTION(__divdc3, double, ComplexDivide)
SUSHISYCL_COMPLEX_FUNCTION(__divsc3, float, ComplexDivide)

#undef SUSHISYCL_COMPLEX_FUNCTION

#if defined(_WIN32)
// Microsoft's headers import these functions from a DLL, which device code does not do.
#pragma clang diagnostic ignored "-Wignored-attributes"

/// @brief Defines the functions of Microsoft's `<complex>` for @p Number, with @p F in their names.
#define SUSHISYCL_COMPLEX_HELPERS(Number, F)                                                       \
    extern "C" inline Number _##F##Cosh(Number x, Number factor) noexcept                          \
    {                                                                                              \
        return SushiSYCL::DeviceMath::ScaledCosh{}(x, factor);                                     \
    }                                                                                              \
    extern "C" inline Number _##F##Sinh(Number x, Number factor) noexcept                          \
    {                                                                                              \
        return SushiSYCL::DeviceMath::ScaledSinh{}(x, factor);                                     \
    }                                                                                              \
    extern "C" inline short _##F##Exp(Number* x, Number factor, short exponent) noexcept           \
    {                                                                                              \
        *x = SushiSYCL::DeviceMath::ScaledExp{}(*x, factor, exponent);                             \
        return static_cast<short>(__builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL,             \
                                                       FP_SUBNORMAL, FP_ZERO, *x));                \
    }

SUSHISYCL_COMPLEX_HELPERS(double, )
SUSHISYCL_COMPLEX_HELPERS(float, F)

#undef SUSHISYCL_COMPLEX_HELPERS
#endif
#pragma clang diagnostic pop
#endif
