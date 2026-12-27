/**************************************************************************/
/* nvptx_math.hpp                                                         */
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
 * @file nvptx_math.hpp
 * @brief Declares the math functions of kernels on an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/device/target_nvptx/README.md
 */

#pragma once

namespace SushiSYCL::TargetNvptx
{
    /// @brief Holds the functions of NVIDIA's libdevice, which the driver links into the pass.
    namespace Libdevice
    {
/// @brief Declares libdevice's @p name for `float` and `double` with one operand.
#define SUSHISYCL_LIBDEVICE_UNARY(name)                                                            \
    extern "C" __attribute__((sycl_device, const)) float __nv_##name##f(float);                    \
    extern "C" __attribute__((sycl_device, const)) double __nv_##name(double);
/// @brief Declares libdevice's @p name for `float` and `double` with two operands.
#define SUSHISYCL_LIBDEVICE_BINARY(name)                                                           \
    extern "C" __attribute__((sycl_device, const)) float __nv_##name##f(float, float);             \
    extern "C" __attribute__((sycl_device, const)) double __nv_##name(double, double);

        SUSHISYCL_LIBDEVICE_UNARY(acos)
        SUSHISYCL_LIBDEVICE_UNARY(acosh)
        SUSHISYCL_LIBDEVICE_UNARY(asin)
        SUSHISYCL_LIBDEVICE_UNARY(asinh)
        SUSHISYCL_LIBDEVICE_UNARY(atan)
        SUSHISYCL_LIBDEVICE_UNARY(atanh)
        SUSHISYCL_LIBDEVICE_UNARY(cbrt)
        SUSHISYCL_LIBDEVICE_UNARY(cos)
        SUSHISYCL_LIBDEVICE_UNARY(cosh)
        SUSHISYCL_LIBDEVICE_UNARY(cospi)
        SUSHISYCL_LIBDEVICE_UNARY(erf)
        SUSHISYCL_LIBDEVICE_UNARY(erfc)
        SUSHISYCL_LIBDEVICE_UNARY(exp)
        SUSHISYCL_LIBDEVICE_UNARY(exp10)
        SUSHISYCL_LIBDEVICE_UNARY(exp2)
        SUSHISYCL_LIBDEVICE_UNARY(expm1)
        SUSHISYCL_LIBDEVICE_UNARY(lgamma)
        SUSHISYCL_LIBDEVICE_UNARY(log)
        SUSHISYCL_LIBDEVICE_UNARY(log10)
        SUSHISYCL_LIBDEVICE_UNARY(log1p)
        SUSHISYCL_LIBDEVICE_UNARY(log2)
        SUSHISYCL_LIBDEVICE_UNARY(round)
        SUSHISYCL_LIBDEVICE_UNARY(rsqrt)
        SUSHISYCL_LIBDEVICE_UNARY(sin)
        SUSHISYCL_LIBDEVICE_UNARY(sinh)
        SUSHISYCL_LIBDEVICE_UNARY(sinpi)
        SUSHISYCL_LIBDEVICE_UNARY(tan)
        SUSHISYCL_LIBDEVICE_UNARY(tanh)
        SUSHISYCL_LIBDEVICE_UNARY(tgamma)
        SUSHISYCL_LIBDEVICE_BINARY(atan2)
        SUSHISYCL_LIBDEVICE_BINARY(fmod)
        SUSHISYCL_LIBDEVICE_BINARY(hypot)
        SUSHISYCL_LIBDEVICE_BINARY(pow)
        SUSHISYCL_LIBDEVICE_BINARY(remainder)

#undef SUSHISYCL_LIBDEVICE_UNARY
#undef SUSHISYCL_LIBDEVICE_BINARY

        /// @brief Returns a number scaled by a power of two.
        extern "C" __attribute__((sycl_device, const)) float __nv_ldexpf(float, int);
        /// @brief Returns a number scaled by a power of two.
        extern "C" __attribute__((sycl_device, const)) double __nv_ldexp(double, int);
        /// @brief Returns a number raised to a whole power.
        extern "C" __attribute__((sycl_device, const)) float __nv_powif(float, int);
        /// @brief Returns a number raised to a whole power.
        extern "C" __attribute__((sycl_device, const)) double __nv_powi(double, int);
        /// @brief Writes the sine and the cosine of a number.
        extern "C" __attribute__((sycl_device)) void __nv_sincosf(float, float*, float*);
        /// @brief Writes the sine and the cosine of a number.
        extern "C" __attribute__((sycl_device)) void __nv_sincos(double, double*, double*);
    } // namespace Libdevice

/// @brief Declares @p name for `float` and `double` as libdevice computes it.
#define SUSHISYCL_LIBDEVICE_FUNCTION(name)                                                         \
    template <typename... Others>                                                                  \
    [[nodiscard]] static float name(float first, Others... others) noexcept                        \
    {                                                                                              \
        return Libdevice::__nv_##name##f(first, others...);                                        \
    }                                                                                              \
    template <typename... Others>                                                                  \
    [[nodiscard]] static double name(double first, Others... others) noexcept                      \
    {                                                                                              \
        return Libdevice::__nv_##name(first, others...);                                           \
    }

/// @brief Declares @p name for `float` and `double` as one instruction of the device.
///
/// The `__builtin_` form of these names calls the library's function, which calls this one.
#define SUSHISYCL_ELEMENTWISE_INSTRUCTION(name)                                                    \
    template <typename... Others>                                                                  \
    [[nodiscard]] static float name(float first, Others... others) noexcept                        \
    {                                                                                              \
        return __builtin_elementwise_##name(first, others...);                                     \
    }                                                                                              \
    template <typename... Others>                                                                  \
    [[nodiscard]] static double name(double first, Others... others) noexcept                      \
    {                                                                                              \
        return __builtin_elementwise_##name(first, others...);                                     \
    }

/// @brief Declares @p name for `float` and `double` as one instruction of the device.
#define SUSHISYCL_INSTRUCTION(name)                                                                \
    template <typename... Others>                                                                  \
    [[nodiscard]] static float name(float first, Others... others) noexcept                        \
    {                                                                                              \
        return __builtin_##name##f(first, others...);                                              \
    }                                                                                              \
    template <typename... Others>                                                                  \
    [[nodiscard]] static double name(double first, Others... others) noexcept                      \
    {                                                                                              \
        return __builtin_##name(first, others...);                                                 \
    }

    /// @brief Computes with the instructions of the device, and with libdevice where it has none.
    struct NvptxMath
    {
            SUSHISYCL_LIBDEVICE_FUNCTION(acos)
            SUSHISYCL_LIBDEVICE_FUNCTION(acosh)
            SUSHISYCL_LIBDEVICE_FUNCTION(asin)
            SUSHISYCL_LIBDEVICE_FUNCTION(asinh)
            SUSHISYCL_LIBDEVICE_FUNCTION(atan)
            SUSHISYCL_LIBDEVICE_FUNCTION(atan2)
            SUSHISYCL_LIBDEVICE_FUNCTION(atanh)
            SUSHISYCL_LIBDEVICE_FUNCTION(cbrt)
            SUSHISYCL_LIBDEVICE_FUNCTION(cos)
            SUSHISYCL_LIBDEVICE_FUNCTION(cosh)
            SUSHISYCL_LIBDEVICE_FUNCTION(cospi)
            SUSHISYCL_LIBDEVICE_FUNCTION(erf)
            SUSHISYCL_LIBDEVICE_FUNCTION(erfc)
            SUSHISYCL_LIBDEVICE_FUNCTION(exp)
            SUSHISYCL_LIBDEVICE_FUNCTION(exp10)
            SUSHISYCL_LIBDEVICE_FUNCTION(exp2)
            SUSHISYCL_LIBDEVICE_FUNCTION(expm1)
            SUSHISYCL_LIBDEVICE_FUNCTION(fmod)
            SUSHISYCL_LIBDEVICE_FUNCTION(hypot)
            SUSHISYCL_LIBDEVICE_FUNCTION(ldexp)
            SUSHISYCL_LIBDEVICE_FUNCTION(lgamma)
            SUSHISYCL_LIBDEVICE_FUNCTION(log)
            SUSHISYCL_LIBDEVICE_FUNCTION(log10)
            SUSHISYCL_LIBDEVICE_FUNCTION(log1p)
            SUSHISYCL_LIBDEVICE_FUNCTION(log2)
            SUSHISYCL_LIBDEVICE_FUNCTION(pow)
            SUSHISYCL_LIBDEVICE_FUNCTION(remainder)
            SUSHISYCL_LIBDEVICE_FUNCTION(round)
            SUSHISYCL_LIBDEVICE_FUNCTION(rsqrt)
            SUSHISYCL_LIBDEVICE_FUNCTION(sin)
            SUSHISYCL_LIBDEVICE_FUNCTION(sinh)
            SUSHISYCL_LIBDEVICE_FUNCTION(sinpi)
            SUSHISYCL_LIBDEVICE_FUNCTION(tan)
            SUSHISYCL_LIBDEVICE_FUNCTION(tanh)
            SUSHISYCL_LIBDEVICE_FUNCTION(tgamma)
            SUSHISYCL_INSTRUCTION(ceil)
            SUSHISYCL_INSTRUCTION(copysign)
            SUSHISYCL_INSTRUCTION(fabs)
            SUSHISYCL_INSTRUCTION(floor)
            SUSHISYCL_ELEMENTWISE_INSTRUCTION(fma)
            SUSHISYCL_INSTRUCTION(fmax)
            SUSHISYCL_INSTRUCTION(fmin)
            SUSHISYCL_INSTRUCTION(rint)
            SUSHISYCL_ELEMENTWISE_INSTRUCTION(sqrt)
            SUSHISYCL_INSTRUCTION(trunc)

            /// @brief Returns @p x raised to the power @p exponent.
            [[nodiscard]] static float pown(float x, int exponent) noexcept
            {
                return Libdevice::__nv_powif(x, exponent);
            }

            /// @brief Returns @p x raised to the power @p exponent.
            [[nodiscard]] static double pown(double x, int exponent) noexcept
            {
                return Libdevice::__nv_powi(x, exponent);
            }

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            [[nodiscard]] static float sincos(float x, float& cosine) noexcept
            {
                float sine;
                Libdevice::__nv_sincosf(x, &sine, &cosine);
                return sine;
            }

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            [[nodiscard]] static double sincos(double x, double& cosine) noexcept
            {
                double sine;
                Libdevice::__nv_sincos(x, &sine, &cosine);
                return sine;
            }
    };

#undef SUSHISYCL_LIBDEVICE_FUNCTION
#undef SUSHISYCL_ELEMENTWISE_INSTRUCTION
#undef SUSHISYCL_INSTRUCTION
} // namespace SushiSYCL::TargetNvptx
