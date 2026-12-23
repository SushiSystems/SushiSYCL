/**************************************************************************/
/* common_functions.hpp                                                   */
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
 * @file common_functions.hpp
 * @brief Declares the functions that limit, blend and compare numbers.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/blending_functions.hpp>
#include <SushiSYCL/device_math/choice_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Declares @p name of one operand that holds one floating-point number or several.
#define SUSHISYCL_COMMON_OF_1(name, Function)                                                      \
    template <typename GenFloat, typename Result = SushiSYCL::Api::FloatValues<GenFloat>>          \
    [[nodiscard]] Result name(const GenFloat& x) noexcept                                          \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x);    \
    }

/// @brief Declares @p name of two integers or floating-point numbers, or of several and one.
#define SUSHISYCL_COMMON_CHOICE(name, Function)                                                    \
    template <typename GenType1, typename GenType2,                                                \
              typename Result = SushiSYCL::Api::NumberValues<GenType1, GenType2>>                  \
    [[nodiscard]] Result(name)(const GenType1& x, const GenType2& y) noexcept                      \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }                                                                                              \
    template <typename NonScalar, typename Result = SushiSYCL::Api::NumberGroup<NonScalar>>        \
    [[nodiscard]] Result(name)(const NonScalar& x, typename NonScalar::value_type y) noexcept      \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }

        SUSHISYCL_COMMON_OF_1(degrees, Degrees)
        SUSHISYCL_COMMON_OF_1(radians, Radians)
        SUSHISYCL_COMMON_OF_1(sign, Sign)

        SUSHISYCL_COMMON_CHOICE(max, Max)
        SUSHISYCL_COMMON_CHOICE(min, Min)

#undef SUSHISYCL_COMMON_OF_1
#undef SUSHISYCL_COMMON_CHOICE

        /// @brief Returns @p x kept between @p minval and @p maxval.
        /// @pre No number of @p minval is above the one of @p maxval.
        template <typename GenType1, typename GenType2, typename GenType3,
                  typename Result = SushiSYCL::Api::NumberValues<GenType1, GenType2, GenType3>>
        [[nodiscard]] Result clamp(const GenType1& x, const GenType2& minval,
                                   const GenType3& maxval) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Clamp{}, x,
                                                             minval, maxval);
        }

        /// @brief Returns each number of @p x kept between @p minval and @p maxval.
        /// @pre @p minval is not above @p maxval.
        template <typename NonScalar, typename Result = SushiSYCL::Api::NumberGroup<NonScalar>>
        [[nodiscard]] Result clamp(const NonScalar& x, typename NonScalar::value_type minval,
                                   typename NonScalar::value_type maxval) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Clamp{}, x,
                                                             minval, maxval);
        }

        /// @brief Returns the blend of @p x and @p y, of which @p a is the share of @p y.
        /// @pre The share is between 0 and 1.
        template <typename GenFloat1, typename GenFloat2, typename GenFloat3,
                  typename Result = SushiSYCL::Api::FloatValues<GenFloat1, GenFloat2, GenFloat3>>
        [[nodiscard]] Result mix(const GenFloat1& x, const GenFloat2& y,
                                 const GenFloat3& a) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Mix{}, x, y, a);
        }

        /// @brief Returns the blend of @p x and @p y with one share for all numbers.
        /// @pre The share is between 0 and 1.
        template <typename NonScalar1, typename NonScalar2,
                  typename Result = SushiSYCL::Api::FloatGroup<NonScalar1, NonScalar2>>
        [[nodiscard]] Result mix(const NonScalar1& x, const NonScalar2& y,
                                 typename NonScalar1::value_type a) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Mix{}, x, y, a);
        }

        /// @brief Returns 0 where @p x is below @p edge and 1 elsewhere.
        template <typename GenFloat1, typename GenFloat2,
                  typename Result = SushiSYCL::Api::FloatValues<GenFloat1, GenFloat2>>
        [[nodiscard]] Result step(const GenFloat1& edge, const GenFloat2& x) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Step{}, edge,
                                                             x);
        }

        /// @brief Returns 0 where @p x is below the one @p edge and 1 elsewhere.
        template <typename NonScalar, typename Result = SushiSYCL::Api::FloatGroup<NonScalar>>
        [[nodiscard]] Result step(typename NonScalar::value_type edge, const NonScalar& x) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Step{}, edge,
                                                             x);
        }

        /// @brief Returns a curve from 0 at @p edge0 to 1 at @p edge1, level at both.
        /// @pre @p edge0 is below @p edge1.
        template <typename GenFloat1, typename GenFloat2, typename GenFloat3,
                  typename Result = SushiSYCL::Api::FloatValues<GenFloat1, GenFloat2, GenFloat3>>
        [[nodiscard]] Result smoothstep(const GenFloat1& edge0, const GenFloat2& edge1,
                                        const GenFloat3& x) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Smoothstep{},
                                                             edge0, edge1, x);
        }

        /// @brief Returns a curve from 0 at the one @p edge0 to 1 at the one @p edge1.
        /// @pre @p edge0 is below @p edge1.
        template <typename NonScalar, typename Result = SushiSYCL::Api::FloatGroup<NonScalar>>
        [[nodiscard]] Result smoothstep(typename NonScalar::value_type edge0,
                                        typename NonScalar::value_type edge1,
                                        const NonScalar& x) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Smoothstep{},
                                                             edge0, edge1, x);
        }
    } // namespace sushisycl_v0
} // namespace sycl
