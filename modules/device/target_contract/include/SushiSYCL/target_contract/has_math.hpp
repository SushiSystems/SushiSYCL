/**************************************************************************/
/* has_math.hpp                                                           */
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
 * @file has_math.hpp
 * @brief Declares what a device target supplies to the math functions of kernels.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

namespace SushiSYCL
{
    /// @brief Is true for a type that computes the functions the math of kernels is made of.
    template <typename Target, typename Number, typename = void>
    inline constexpr bool has_math_of_v = false;

    /// @brief Asks each function for a @p Number; a wider result would widen the sum.
    template <typename Target, typename Number>
    inline constexpr bool has_math_of_v<
        Target, Number,
        std::void_t<
            decltype(Target::acos(Number{}) + Target::acosh(Number{}) + Target::asin(Number{}) +
                     Target::asinh(Number{}) + Target::atan(Number{}) + Target::atanh(Number{}) +
                     Target::cos(Number{}) + Target::cosh(Number{}) + Target::cospi(Number{}) +
                     Target::sin(Number{}) + Target::sinh(Number{}) + Target::sinpi(Number{}) +
                     Target::tan(Number{}) + Target::tanh(Number{}) +
                     Target::sincos(Number{}, *static_cast<Number*>(nullptr)) +
                     Target::atan2(Number{}, Number{})),
            decltype(Target::exp(Number{}) + Target::exp2(Number{}) + Target::exp10(Number{}) +
                     Target::expm1(Number{}) + Target::log(Number{}) + Target::log2(Number{}) +
                     Target::log10(Number{}) + Target::log1p(Number{}) +
                     Target::pow(Number{}, Number{}) + Target::pown(Number{}, 0) +
                     Target::ldexp(Number{}, 0)),
            decltype(Target::sqrt(Number{}) + Target::rsqrt(Number{}) + Target::cbrt(Number{}) +
                     Target::hypot(Number{}, Number{}) + Target::erf(Number{}) +
                     Target::erfc(Number{}) + Target::lgamma(Number{}) + Target::tgamma(Number{})),
            decltype(Target::ceil(Number{}) + Target::floor(Number{}) + Target::rint(Number{}) +
                     Target::round(Number{}) + Target::trunc(Number{}) + Target::fabs(Number{}) +
                     Target::copysign(Number{}, Number{}) + Target::fmax(Number{}, Number{}) +
                     Target::fmin(Number{}, Number{}) + Target::fmod(Number{}, Number{}) +
                     Target::remainder(Number{}, Number{}) +
                     Target::fma(Number{}, Number{}, Number{}))>> =
        std::is_same_v<decltype(Target::acos(Number{}) + Target::atan2(Number{}, Number{}) +
                                Target::exp(Number{}) + Target::pow(Number{}, Number{}) +
                                Target::sqrt(Number{}) + Target::floor(Number{}) +
                                Target::fma(Number{}, Number{}, Number{})),
                       Number>;

    /// @brief Is true for a type that turns the bits of a 16-bit number into a number and back.
    template <typename Target, typename = void>
    inline constexpr bool has_half_conversions_v = false;

    /// @brief Asks for `widen_half(bits)` and `narrow_to_half(number)`.
    template <typename Target>
    inline constexpr bool
        has_half_conversions_v<Target, std::void_t<decltype(Target::widen_half(std::uint16_t{})),
                                                   decltype(Target::narrow_to_half(0.0F)),
                                                   decltype(Target::narrow_to_half(0.0))>> =
            std::is_same_v<decltype(Target::widen_half(std::uint16_t{})), float> &&
            std::is_same_v<decltype(Target::narrow_to_half(0.0F)), std::uint16_t> &&
            std::is_same_v<decltype(Target::narrow_to_half(0.0)), std::uint16_t>;

    /// @brief Says whether @p Target computes for `float`, `double` and 16-bit numbers.
    template <typename Target>
    inline constexpr bool has_math_v =
        has_math_of_v<Target, float> && has_math_of_v<Target, double> &&
        has_half_conversions_v<Target>;
} // namespace SushiSYCL
