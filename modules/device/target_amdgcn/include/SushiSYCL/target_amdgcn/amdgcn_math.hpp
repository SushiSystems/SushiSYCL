/**************************************************************************/
/* amdgcn_math.hpp                                                        */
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
 * @file amdgcn_math.hpp
 * @brief Declares the math functions of kernels on an AMD GPU.
 * @author Mustafa Garip
 * @see modules/device/target_amdgcn/README.md
 */

#pragma once

namespace SushiSYCL::TargetAmdgcn
{
    /// @brief Holds the functions of AMD's `ocml`, which the driver links into the code object.
    namespace Ocml
    {
/// @brief Declares `ocml`'s @p name for `float` and `double` with one operand.
#define SUSHISYCL_OCML_UNARY(name)                                                                 \
    extern "C" __attribute__((sycl_device, const)) float __ocml_##name##_f32(float);               \
    extern "C" __attribute__((sycl_device, const)) double __ocml_##name##_f64(double);
/// @brief Declares `ocml`'s @p name for `float` and `double` with two operands.
#define SUSHISYCL_OCML_BINARY(name)                                                                \
    extern "C" __attribute__((sycl_device, const)) float __ocml_##name##_f32(float, float);        \
    extern "C" __attribute__((sycl_device, const)) double __ocml_##name##_f64(double, double);

        SUSHISYCL_OCML_UNARY(acos)
        SUSHISYCL_OCML_UNARY(acosh)
        SUSHISYCL_OCML_UNARY(asin)
        SUSHISYCL_OCML_UNARY(asinh)
        SUSHISYCL_OCML_UNARY(atan)
        SUSHISYCL_OCML_UNARY(atanh)
        SUSHISYCL_OCML_UNARY(cbrt)
        SUSHISYCL_OCML_UNARY(cos)
        SUSHISYCL_OCML_UNARY(cosh)
        SUSHISYCL_OCML_UNARY(cospi)
        SUSHISYCL_OCML_UNARY(erf)
        SUSHISYCL_OCML_UNARY(erfc)
        SUSHISYCL_OCML_UNARY(exp)
        SUSHISYCL_OCML_UNARY(exp10)
        SUSHISYCL_OCML_UNARY(exp2)
        SUSHISYCL_OCML_UNARY(expm1)
        SUSHISYCL_OCML_UNARY(lgamma)
        SUSHISYCL_OCML_UNARY(log)
        SUSHISYCL_OCML_UNARY(log10)
        SUSHISYCL_OCML_UNARY(log1p)
        SUSHISYCL_OCML_UNARY(log2)
        SUSHISYCL_OCML_UNARY(round)
        SUSHISYCL_OCML_UNARY(rsqrt)
        SUSHISYCL_OCML_UNARY(sin)
        SUSHISYCL_OCML_UNARY(sinh)
        SUSHISYCL_OCML_UNARY(sinpi)
        SUSHISYCL_OCML_UNARY(tan)
        SUSHISYCL_OCML_UNARY(tanh)
        SUSHISYCL_OCML_UNARY(tgamma)
        SUSHISYCL_OCML_BINARY(atan2)
        SUSHISYCL_OCML_BINARY(fmod)
        SUSHISYCL_OCML_BINARY(hypot)
        SUSHISYCL_OCML_BINARY(pow)
        SUSHISYCL_OCML_BINARY(remainder)

#undef SUSHISYCL_OCML_UNARY
#undef SUSHISYCL_OCML_BINARY

        /// @brief Returns a number raised to a whole power.
        extern "C" __attribute__((sycl_device, const)) float __ocml_pown_f32(float, int);
        /// @brief Returns a number raised to a whole power.
        extern "C" __attribute__((sycl_device, const)) double __ocml_pown_f64(double, int);
        /// @brief Returns the sine of a number and writes its cosine.
        extern "C" __attribute__((sycl_device)) float
        __ocml_sincos_f32(float, __attribute__((opencl_private)) float*);
        /// @brief Returns the sine of a number and writes its cosine.
        extern "C" __attribute__((sycl_device)) double
        __ocml_sincos_f64(double, __attribute__((opencl_private)) double*);
    } // namespace Ocml

/// @brief Declares @p name for `float` and `double` as `ocml` computes it.
#define SUSHISYCL_OCML_FUNCTION(name)                                                              \
    template <typename... Others>                                                                  \
    [[nodiscard]] static float name(float first, Others... others) noexcept                        \
    {                                                                                              \
        return Ocml::__ocml_##name##_f32(first, others...);                                        \
    }                                                                                              \
    template <typename... Others>                                                                  \
    [[nodiscard]] static double name(double first, Others... others) noexcept                      \
    {                                                                                              \
        return Ocml::__ocml_##name##_f64(first, others...);                                        \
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

    /// @brief Returns @p address as a pointer into the memory of the work-item.
    template <typename Number>
    [[nodiscard]] auto in_private(Number* address) noexcept
    {
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wsycl-strict"
        return (__attribute__((opencl_private)) Number*)address;
#pragma clang diagnostic pop
    }

    /// @brief Computes with the instructions of the device, and with `ocml` where it has none.
    struct AmdgcnMath
    {
            SUSHISYCL_OCML_FUNCTION(acos)
            SUSHISYCL_OCML_FUNCTION(acosh)
            SUSHISYCL_OCML_FUNCTION(asin)
            SUSHISYCL_OCML_FUNCTION(asinh)
            SUSHISYCL_OCML_FUNCTION(atan)
            SUSHISYCL_OCML_FUNCTION(atan2)
            SUSHISYCL_OCML_FUNCTION(atanh)
            SUSHISYCL_OCML_FUNCTION(cbrt)
            SUSHISYCL_OCML_FUNCTION(cos)
            SUSHISYCL_OCML_FUNCTION(cosh)
            SUSHISYCL_OCML_FUNCTION(cospi)
            SUSHISYCL_OCML_FUNCTION(erf)
            SUSHISYCL_OCML_FUNCTION(erfc)
            SUSHISYCL_OCML_FUNCTION(exp)
            SUSHISYCL_OCML_FUNCTION(exp10)
            SUSHISYCL_OCML_FUNCTION(exp2)
            SUSHISYCL_OCML_FUNCTION(expm1)
            SUSHISYCL_OCML_FUNCTION(fmod)
            SUSHISYCL_OCML_FUNCTION(hypot)
            SUSHISYCL_OCML_FUNCTION(lgamma)
            SUSHISYCL_OCML_FUNCTION(log)
            SUSHISYCL_OCML_FUNCTION(log10)
            SUSHISYCL_OCML_FUNCTION(log1p)
            SUSHISYCL_OCML_FUNCTION(log2)
            SUSHISYCL_OCML_FUNCTION(pow)
            SUSHISYCL_OCML_FUNCTION(pown)
            SUSHISYCL_OCML_FUNCTION(remainder)
            SUSHISYCL_OCML_FUNCTION(round)
            SUSHISYCL_OCML_FUNCTION(rsqrt)
            SUSHISYCL_OCML_FUNCTION(sin)
            SUSHISYCL_OCML_FUNCTION(sinh)
            SUSHISYCL_OCML_FUNCTION(sinpi)
            SUSHISYCL_OCML_FUNCTION(tan)
            SUSHISYCL_OCML_FUNCTION(tanh)
            SUSHISYCL_OCML_FUNCTION(tgamma)
            SUSHISYCL_INSTRUCTION(ceil)
            SUSHISYCL_INSTRUCTION(copysign)
            SUSHISYCL_INSTRUCTION(fabs)
            SUSHISYCL_INSTRUCTION(floor)
            SUSHISYCL_ELEMENTWISE_INSTRUCTION(fma)
            SUSHISYCL_INSTRUCTION(fmax)
            SUSHISYCL_INSTRUCTION(fmin)
            SUSHISYCL_ELEMENTWISE_INSTRUCTION(ldexp)
            SUSHISYCL_INSTRUCTION(rint)
            SUSHISYCL_ELEMENTWISE_INSTRUCTION(sqrt)
            SUSHISYCL_INSTRUCTION(trunc)

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            [[nodiscard]] static float sincos(float x, float& cosine) noexcept
            {
                float written;
                const float sine = Ocml::__ocml_sincos_f32(x, in_private(&written));
                cosine = written;
                return sine;
            }

            /// @brief Returns the sine of @p x and writes its cosine to @p cosine.
            [[nodiscard]] static double sincos(double x, double& cosine) noexcept
            {
                double written;
                const double sine = Ocml::__ocml_sincos_f64(x, in_private(&written));
                cosine = written;
                return sine;
            }
    };

#undef SUSHISYCL_OCML_FUNCTION
#undef SUSHISYCL_ELEMENTWISE_INSTRUCTION
#undef SUSHISYCL_INSTRUCTION
} // namespace SushiSYCL::TargetAmdgcn
