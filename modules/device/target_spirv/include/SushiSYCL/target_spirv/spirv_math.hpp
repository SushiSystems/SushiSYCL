/**************************************************************************/
/* spirv_math.hpp                                                         */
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
 * @file spirv_math.hpp
 * @brief Declares the math functions of kernels in SPIR-V.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

/// @brief Declares OpenCL.std's @p name for `float` and `double` with one operand.
#define SUSHISYCL_OPENCL_UNARY(name)                                                               \
    extern __attribute__((sycl_device, const)) float __spirv_ocl_##name(float) noexcept;           \
    extern __attribute__((sycl_device, const)) double __spirv_ocl_##name(double) noexcept;
/// @brief Declares OpenCL.std's @p name for `float` and `double` with two operands.
#define SUSHISYCL_OPENCL_BINARY(name)                                                              \
    extern __attribute__((sycl_device, const)) float __spirv_ocl_##name(float, float) noexcept;    \
    extern __attribute__((sycl_device, const)) double __spirv_ocl_##name(double, double) noexcept;
/// @brief Declares OpenCL.std's @p name for `float` and `double` with a whole second operand.
#define SUSHISYCL_OPENCL_WHOLE(name)                                                               \
    extern __attribute__((sycl_device, const)) float __spirv_ocl_##name(float, int) noexcept;      \
    extern __attribute__((sycl_device, const)) double __spirv_ocl_##name(double, int) noexcept;

SUSHISYCL_OPENCL_UNARY(acos)
SUSHISYCL_OPENCL_UNARY(acosh)
SUSHISYCL_OPENCL_UNARY(asin)
SUSHISYCL_OPENCL_UNARY(asinh)
SUSHISYCL_OPENCL_UNARY(atan)
SUSHISYCL_OPENCL_UNARY(atanh)
SUSHISYCL_OPENCL_UNARY(cbrt)
SUSHISYCL_OPENCL_UNARY(ceil)
SUSHISYCL_OPENCL_UNARY(cos)
SUSHISYCL_OPENCL_UNARY(cosh)
SUSHISYCL_OPENCL_UNARY(cospi)
SUSHISYCL_OPENCL_UNARY(erf)
SUSHISYCL_OPENCL_UNARY(erfc)
SUSHISYCL_OPENCL_UNARY(exp)
SUSHISYCL_OPENCL_UNARY(exp10)
SUSHISYCL_OPENCL_UNARY(exp2)
SUSHISYCL_OPENCL_UNARY(expm1)
SUSHISYCL_OPENCL_UNARY(fabs)
SUSHISYCL_OPENCL_UNARY(floor)
SUSHISYCL_OPENCL_UNARY(lgamma)
SUSHISYCL_OPENCL_UNARY(log)
SUSHISYCL_OPENCL_UNARY(log10)
SUSHISYCL_OPENCL_UNARY(log1p)
SUSHISYCL_OPENCL_UNARY(log2)
SUSHISYCL_OPENCL_UNARY(rint)
SUSHISYCL_OPENCL_UNARY(round)
SUSHISYCL_OPENCL_UNARY(rsqrt)
SUSHISYCL_OPENCL_UNARY(sin)
SUSHISYCL_OPENCL_UNARY(sinh)
SUSHISYCL_OPENCL_UNARY(sinpi)
SUSHISYCL_OPENCL_UNARY(sqrt)
SUSHISYCL_OPENCL_UNARY(tan)
SUSHISYCL_OPENCL_UNARY(tanh)
SUSHISYCL_OPENCL_UNARY(tgamma)
SUSHISYCL_OPENCL_UNARY(trunc)
SUSHISYCL_OPENCL_BINARY(atan2)
SUSHISYCL_OPENCL_BINARY(copysign)
SUSHISYCL_OPENCL_BINARY(fmax)
SUSHISYCL_OPENCL_BINARY(fmin)
SUSHISYCL_OPENCL_BINARY(fmod)
SUSHISYCL_OPENCL_BINARY(hypot)
SUSHISYCL_OPENCL_BINARY(pow)
SUSHISYCL_OPENCL_BINARY(remainder)
SUSHISYCL_OPENCL_WHOLE(ldexp)
SUSHISYCL_OPENCL_WHOLE(pown)

#undef SUSHISYCL_OPENCL_UNARY
#undef SUSHISYCL_OPENCL_BINARY
#undef SUSHISYCL_OPENCL_WHOLE

/// @brief Returns a product and a sum of numbers with one rounding.
extern __attribute__((sycl_device, const)) float __spirv_ocl_fma(float, float, float) noexcept;
/// @brief Returns a product and a sum of numbers with one rounding.
extern __attribute__((sycl_device, const)) double __spirv_ocl_fma(double, double, double) noexcept;
/// @brief Returns the sine of a number and writes its cosine.
extern __attribute__((sycl_device)) float __spirv_ocl_sincos(float, float*) noexcept;
/// @brief Returns the sine of a number and writes its cosine.
extern __attribute__((sycl_device)) double __spirv_ocl_sincos(double, double*) noexcept;

namespace SushiSYCL::TargetSpirv
{
/// @brief Declares @p name for `float` and `double` as an instruction of OpenCL.std.
#define SUSHISYCL_OPENCL_FUNCTION(name)                                                            \
    template <typename Number, typename... Others>                                                 \
    [[nodiscard]] static Number name(Number first, Others... others) noexcept                      \
    {                                                                                              \
        return __spirv_ocl_##name(first, others...);                                               \
    }

    /// @brief Computes with the instructions of OpenCL.std, whose code the driver supplies.
    struct SpirvMath
    {
            SUSHISYCL_OPENCL_FUNCTION(acos)
            SUSHISYCL_OPENCL_FUNCTION(acosh)
            SUSHISYCL_OPENCL_FUNCTION(asin)
            SUSHISYCL_OPENCL_FUNCTION(asinh)
            SUSHISYCL_OPENCL_FUNCTION(atan)
            SUSHISYCL_OPENCL_FUNCTION(atan2)
            SUSHISYCL_OPENCL_FUNCTION(atanh)
            SUSHISYCL_OPENCL_FUNCTION(cbrt)
            SUSHISYCL_OPENCL_FUNCTION(ceil)
            SUSHISYCL_OPENCL_FUNCTION(copysign)
            SUSHISYCL_OPENCL_FUNCTION(cos)
            SUSHISYCL_OPENCL_FUNCTION(cosh)
            SUSHISYCL_OPENCL_FUNCTION(cospi)
            SUSHISYCL_OPENCL_FUNCTION(erf)
            SUSHISYCL_OPENCL_FUNCTION(erfc)
            SUSHISYCL_OPENCL_FUNCTION(exp)
            SUSHISYCL_OPENCL_FUNCTION(exp10)
            SUSHISYCL_OPENCL_FUNCTION(exp2)
            SUSHISYCL_OPENCL_FUNCTION(expm1)
            SUSHISYCL_OPENCL_FUNCTION(fabs)
            SUSHISYCL_OPENCL_FUNCTION(floor)
            SUSHISYCL_OPENCL_FUNCTION(fma)
            SUSHISYCL_OPENCL_FUNCTION(fmax)
            SUSHISYCL_OPENCL_FUNCTION(fmin)
            SUSHISYCL_OPENCL_FUNCTION(fmod)
            SUSHISYCL_OPENCL_FUNCTION(hypot)
            SUSHISYCL_OPENCL_FUNCTION(ldexp)
            SUSHISYCL_OPENCL_FUNCTION(lgamma)
            SUSHISYCL_OPENCL_FUNCTION(log)
            SUSHISYCL_OPENCL_FUNCTION(log10)
            SUSHISYCL_OPENCL_FUNCTION(log1p)
            SUSHISYCL_OPENCL_FUNCTION(log2)
            SUSHISYCL_OPENCL_FUNCTION(pow)
            SUSHISYCL_OPENCL_FUNCTION(pown)
            SUSHISYCL_OPENCL_FUNCTION(remainder)
            SUSHISYCL_OPENCL_FUNCTION(rint)
            SUSHISYCL_OPENCL_FUNCTION(round)
            SUSHISYCL_OPENCL_FUNCTION(rsqrt)
            SUSHISYCL_OPENCL_FUNCTION(sin)
            SUSHISYCL_OPENCL_FUNCTION(sinh)
            SUSHISYCL_OPENCL_FUNCTION(sinpi)
            SUSHISYCL_OPENCL_FUNCTION(sqrt)
            SUSHISYCL_OPENCL_FUNCTION(tan)
            SUSHISYCL_OPENCL_FUNCTION(tanh)
            SUSHISYCL_OPENCL_FUNCTION(tgamma)
            SUSHISYCL_OPENCL_FUNCTION(trunc)

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            template <typename Number>
            [[nodiscard]] static Number sincos(Number x, Number& cosine) noexcept
            {
                Number written;
                const Number sine = __spirv_ocl_sincos(x, &written);
                cosine = written;
                return sine;
            }
    };

#undef SUSHISYCL_OPENCL_FUNCTION
} // namespace SushiSYCL::TargetSpirv
