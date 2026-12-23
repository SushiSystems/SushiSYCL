/**************************************************************************/
/* math_functions.hpp                                                     */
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
 * @file math_functions.hpp
 * @brief Declares the math functions of kernels.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/derived_functions.hpp>
#include <SushiSYCL/device_math/output_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Declares @p name of one number, for each type and for several at once.
#define SUSHISYCL_MATH_OF_1(name, Function)                                                        \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float x) noexcept                                                     \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x);                                               \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] double name(double x) noexcept                                                   \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x);                                               \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] half name(half x) noexcept                                                       \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x);                                               \
    }                                                                                              \
    template <typename NonScalar, typename Result = SushiSYCL::Api::FloatGroup<NonScalar>>         \
    [[nodiscard]] Result name(const NonScalar& x) noexcept                                         \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x);    \
    }

/// @brief Declares @p name of two numbers, for each type and for several at once.
#define SUSHISYCL_MATH_OF_2(name, Function)                                                        \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float x, float y) noexcept                                            \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, y);                                            \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] double name(double x, double y) noexcept                                         \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, y);                                            \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] half name(half x, half y) noexcept                                               \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, y);                                            \
    }                                                                                              \
    template <typename NonScalar1, typename NonScalar2,                                            \
              typename Result = SushiSYCL::Api::FloatGroup<NonScalar1, NonScalar2>>                \
    [[nodiscard]] Result name(const NonScalar1& x, const NonScalar2& y) noexcept                   \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }

/// @brief Declares @p name of three numbers, for each type and for several at once.
#define SUSHISYCL_MATH_OF_3(name, Function)                                                        \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float a, float b, float c) noexcept                                   \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(a, b, c);                                         \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] double name(double a, double b, double c) noexcept                               \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(a, b, c);                                         \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] half name(half a, half b, half c) noexcept                                       \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(a, b, c);                                         \
    }                                                                                              \
    template <typename NonScalar1, typename NonScalar2, typename NonScalar3,                       \
              typename Result = SushiSYCL::Api::FloatGroup<NonScalar1, NonScalar2, NonScalar3>>    \
    [[nodiscard]] Result name(const NonScalar1& a, const NonScalar2& b,                            \
                              const NonScalar3& c) noexcept                                        \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, a, b,  \
                                                         c);                                       \
    }

/// @brief Declares @p name of several numbers and one that stands beside each of them.
#define SUSHISYCL_MATH_WITH_NUMBER(name, Function)                                                 \
    template <typename NonScalar, typename Result = SushiSYCL::Api::FloatGroup<NonScalar>>         \
    [[nodiscard]] Result name(const NonScalar& x, typename NonScalar::value_type y) noexcept       \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }

/// @brief Declares @p name of a number and an integer, for each type and for several at once.
#define SUSHISYCL_MATH_WITH_INTEGER(name, Function)                                                \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float x, int k) noexcept                                              \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, k);                                            \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] double name(double x, int k) noexcept                                            \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, k);                                            \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] half name(half x, int k) noexcept                                                \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, k);                                            \
    }                                                                                              \
    template <typename NonScalar1, typename NonScalar2,                                            \
              typename Result = SushiSYCL::Api::FloatGroup<NonScalar1>,                            \
              std::enable_if_t<SushiSYCL::Api::are_alike_v<                                        \
                                   SushiSYCL::Api::ReplacedBy<NonScalar1, int>, NonScalar2>,       \
                               int> = 0>                                                           \
    [[nodiscard]] Result name(const NonScalar1& x, const NonScalar2& k) noexcept                   \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, k); \
    }

/// @brief Declares @p name, which writes as many @p Second as it takes numbers through a pointer.
#define SUSHISYCL_MATH_WITH_OUTPUT(name, Function, Second)                                         \
    template <                                                                                     \
        typename Number, typename Pointer, typename Result = SushiSYCL::Api::FloatValues<Number>,  \
        std::enable_if_t<                                                                          \
            SushiSYCL::Api::is_output_v<Pointer, SushiSYCL::Api::ReplacedBy<Number, Second>>,      \
            int> = 0>                                                                              \
    [[nodiscard]] Result name(const Number& x, Pointer output) noexcept                            \
    {                                                                                              \
        return SushiSYCL::Api::apply_with_output<Result>(SushiSYCL::DeviceMath::Function{},        \
                                                         output, x);                               \
    }

        SUSHISYCL_MATH_OF_1(acos, Acos)
        SUSHISYCL_MATH_OF_1(acosh, Acosh)
        SUSHISYCL_MATH_OF_1(acospi, Acospi)
        SUSHISYCL_MATH_OF_1(asin, Asin)
        SUSHISYCL_MATH_OF_1(asinh, Asinh)
        SUSHISYCL_MATH_OF_1(asinpi, Asinpi)
        SUSHISYCL_MATH_OF_1(atan, Atan)
        SUSHISYCL_MATH_OF_1(atanh, Atanh)
        SUSHISYCL_MATH_OF_1(atanpi, Atanpi)
        SUSHISYCL_MATH_OF_1(cbrt, Cbrt)
        SUSHISYCL_MATH_OF_1(ceil, Ceil)
        SUSHISYCL_MATH_OF_1(cos, Cos)
        SUSHISYCL_MATH_OF_1(cosh, Cosh)
        SUSHISYCL_MATH_OF_1(cospi, Cospi)
        SUSHISYCL_MATH_OF_1(erf, Erf)
        SUSHISYCL_MATH_OF_1(erfc, Erfc)
        SUSHISYCL_MATH_OF_1(exp, Exp)
        SUSHISYCL_MATH_OF_1(exp10, Exp10)
        SUSHISYCL_MATH_OF_1(exp2, Exp2)
        SUSHISYCL_MATH_OF_1(expm1, Expm1)
        SUSHISYCL_MATH_OF_1(fabs, Fabs)
        SUSHISYCL_MATH_OF_1(floor, Floor)
        SUSHISYCL_MATH_OF_1(lgamma, Lgamma)
        SUSHISYCL_MATH_OF_1(log, Log)
        SUSHISYCL_MATH_OF_1(log10, Log10)
        SUSHISYCL_MATH_OF_1(log1p, Log1p)
        SUSHISYCL_MATH_OF_1(log2, Log2)
        SUSHISYCL_MATH_OF_1(logb, Logb)
        SUSHISYCL_MATH_OF_1(rint, Rint)
        SUSHISYCL_MATH_OF_1(round, Round)
        SUSHISYCL_MATH_OF_1(rsqrt, Rsqrt)
        SUSHISYCL_MATH_OF_1(sin, Sin)
        SUSHISYCL_MATH_OF_1(sinh, Sinh)
        SUSHISYCL_MATH_OF_1(sinpi, Sinpi)
        SUSHISYCL_MATH_OF_1(sqrt, Sqrt)
        SUSHISYCL_MATH_OF_1(tan, Tan)
        SUSHISYCL_MATH_OF_1(tanh, Tanh)
        SUSHISYCL_MATH_OF_1(tanpi, Tanpi)
        SUSHISYCL_MATH_OF_1(tgamma, Tgamma)
        SUSHISYCL_MATH_OF_1(trunc, Trunc)

        SUSHISYCL_MATH_OF_2(atan2, Atan2)
        SUSHISYCL_MATH_OF_2(atan2pi, Atan2pi)
        SUSHISYCL_MATH_OF_2(copysign, Copysign)
        SUSHISYCL_MATH_OF_2(fdim, Fdim)
        SUSHISYCL_MATH_OF_2(fmax, Fmax)
        SUSHISYCL_MATH_OF_2(fmin, Fmin)
        SUSHISYCL_MATH_OF_2(fmod, Fmod)
        SUSHISYCL_MATH_OF_2(hypot, Hypot)
        SUSHISYCL_MATH_OF_2(maxmag, Maxmag)
        SUSHISYCL_MATH_OF_2(minmag, Minmag)
        SUSHISYCL_MATH_OF_2(nextafter, Nextafter)
        SUSHISYCL_MATH_OF_2(pow, Pow)
        SUSHISYCL_MATH_OF_2(powr, Powr)
        SUSHISYCL_MATH_OF_2(remainder, Remainder)

        SUSHISYCL_MATH_OF_3(fma, Fma)
        SUSHISYCL_MATH_OF_3(mad, Mad)

        SUSHISYCL_MATH_WITH_NUMBER(fmax, Fmax)
        SUSHISYCL_MATH_WITH_NUMBER(fmin, Fmin)

        SUSHISYCL_MATH_WITH_INTEGER(ldexp, Ldexp)
        SUSHISYCL_MATH_WITH_INTEGER(pown, Pown)
        SUSHISYCL_MATH_WITH_INTEGER(rootn, Rootn)

        SUSHISYCL_MATH_WITH_OUTPUT(fract, Fract, SushiSYCL::Api::NumberOf<Number>)
        SUSHISYCL_MATH_WITH_OUTPUT(frexp, Frexp, int)
        SUSHISYCL_MATH_WITH_OUTPUT(lgamma_r, LgammaR, int)
        SUSHISYCL_MATH_WITH_OUTPUT(modf, Modf, SushiSYCL::Api::NumberOf<Number>)
        SUSHISYCL_MATH_WITH_OUTPUT(sincos, Sincos, SushiSYCL::Api::NumberOf<Number>)

        /// @brief Multiplies each number of @p x with the same power of two.
        template <typename NonScalar, typename Result = SushiSYCL::Api::FloatGroup<NonScalar>>
        [[nodiscard]] Result ldexp(const NonScalar& x, int k) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Ldexp{}, x, k);
        }

        /// @brief Returns what `remainder` does and writes the last bits of the quotient.
        /// @param quo Points to an `int`, or to as many as @p x holds numbers.
        template <typename Number1, typename Number2, typename Pointer,
                  typename Result = SushiSYCL::Api::FloatValues<Number1, Number2>,
                  std::enable_if_t<SushiSYCL::Api::is_output_v<
                                       Pointer, SushiSYCL::Api::ReplacedBy<Number1, int>>,
                                   int> = 0>
        [[nodiscard]] Result remquo(const Number1& x, const Number2& y, Pointer quo) noexcept
        {
            return SushiSYCL::Api::apply_with_output<Result>(SushiSYCL::DeviceMath::Remquo{}, quo,
                                                             x, y);
        }

        /// @brief Returns the exponent of @p x as an integer.
        template <typename = void>
        [[nodiscard]] int ilogb(float x) noexcept
        {
            return SushiSYCL::DeviceMath::Ilogb{}(x);
        }

        /// @brief Returns the exponent of @p x as an integer.
        template <typename = void>
        [[nodiscard]] int ilogb(double x) noexcept
        {
            return SushiSYCL::DeviceMath::Ilogb{}(x);
        }

        /// @brief Returns the exponent of @p x as an integer.
        template <typename = void>
        [[nodiscard]] int ilogb(half x) noexcept
        {
            return SushiSYCL::DeviceMath::Ilogb{}(x);
        }

        /// @brief Returns the exponent of each number of @p x as an integer.
        template <typename NonScalar, typename = SushiSYCL::Api::FloatGroup<NonScalar>,
                  typename Result = SushiSYCL::Api::ReplacedBy<NonScalar, int>>
        [[nodiscard]] Result ilogb(const NonScalar& x) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Ilogb{}, x);
        }

        /// @brief Returns a quiet NaN that carries @p nancode.
        template <typename = void>
        [[nodiscard]] float nan(std::uint32_t nancode) noexcept
        {
            return SushiSYCL::DeviceMath::QuietNan<float>{}(nancode);
        }

        /// @brief Returns a quiet NaN that carries @p nancode.
        template <typename = void>
        [[nodiscard]] double nan(std::uint64_t nancode) noexcept
        {
            return SushiSYCL::DeviceMath::QuietNan<double>{}(nancode);
        }

        /// @brief Returns a quiet NaN that carries @p nancode.
        template <typename = void>
        [[nodiscard]] half nan(std::uint16_t nancode) noexcept
        {
            return SushiSYCL::DeviceMath::QuietNan<half>{}(nancode);
        }

        /// @brief Returns a quiet NaN for each number of @p nancode.
        template <typename NonScalar,
                  std::enable_if_t<SushiSYCL::Api::is_group_v<NonScalar>, int> = 0,
                  typename Float = decltype(nan(SushiSYCL::Api::NumberOf<NonScalar>{})),
                  std::enable_if_t<
                      std::is_same_v<typename SushiSYCL::DeviceMath::FloatFormat<Float>::Bits,
                                     SushiSYCL::Api::NumberOf<NonScalar>>,
                      int> = 0>
        [[nodiscard]] SushiSYCL::Api::ReplacedBy<NonScalar, Float>
        nan(const NonScalar& nancode) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<SushiSYCL::Api::ReplacedBy<NonScalar, Float>>(
                SushiSYCL::DeviceMath::QuietNan<Float>{}, nancode);
        }

#undef SUSHISYCL_MATH_OF_1
#undef SUSHISYCL_MATH_OF_2
#undef SUSHISYCL_MATH_OF_3
#undef SUSHISYCL_MATH_WITH_NUMBER
#undef SUSHISYCL_MATH_WITH_INTEGER
#undef SUSHISYCL_MATH_WITH_OUTPUT
    } // namespace sushisycl_v0
} // namespace sycl
