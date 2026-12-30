/**************************************************************************/
/* microsoft_complex_library.hpp                                          */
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
 * @file microsoft_complex_library.hpp
 * @brief Defines the exponentials Microsoft's `<complex>` calls, for a kernel.
 * @author Mustafa Garip
 * @see modules/device/device_math/README.md
 */

#pragma once

#if defined(__SYCL_DEVICE_ONLY__) && defined(_WIN32)
#include <cmath>

#include <SushiSYCL/device_math/scaled_functions.hpp>

#pragma clang diagnostic push
// Microsoft's headers import these functions from a DLL, which device code does not do.
#pragma clang diagnostic ignored "-Wignored-attributes"

/// @brief Begins a definition whose calls become its body before the optimiser sees them.
#define SUSHISYCL_COMPLEX_FUNCTION extern "C" [[gnu::always_inline]] inline

/// @brief Defines the functions for @p Number, with @p F in their names.
#define SUSHISYCL_COMPLEX_HELPERS(Number, F)                                                       \
    SUSHISYCL_COMPLEX_FUNCTION Number _##F##Cosh(Number x, Number factor) noexcept                 \
    {                                                                                              \
        return SushiSYCL::DeviceMath::ScaledCosh{}(x, factor);                                     \
    }                                                                                              \
    SUSHISYCL_COMPLEX_FUNCTION Number _##F##Sinh(Number x, Number factor) noexcept                 \
    {                                                                                              \
        return SushiSYCL::DeviceMath::ScaledSinh{}(x, factor);                                     \
    }                                                                                              \
    SUSHISYCL_COMPLEX_FUNCTION short _##F##Exp(Number* x, Number factor, short exponent) noexcept  \
    {                                                                                              \
        *x = SushiSYCL::DeviceMath::ScaledExp{}(*x, factor, exponent);                             \
        return static_cast<short>(__builtin_fpclassify(FP_NAN, FP_INFINITE, FP_NORMAL,             \
                                                       FP_SUBNORMAL, FP_ZERO, *x));                \
    }

SUSHISYCL_COMPLEX_HELPERS(double, )
SUSHISYCL_COMPLEX_HELPERS(float, F)

#undef SUSHISYCL_COMPLEX_HELPERS
#undef SUSHISYCL_COMPLEX_FUNCTION
#pragma clang diagnostic pop
#endif
