/**************************************************************************/
/* fast_functions.hpp                                                     */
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
 * @file fast_functions.hpp
 * @brief Declares the math functions that may give up accuracy for speed.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <SushiSYCL/device_math/derived_functions.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Declares @p name of one `float` and of several at once.
#define SUSHISYCL_FAST_OF_1(name, Function)                                                        \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float x) noexcept                                                     \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x);                                               \
    }                                                                                              \
    template <typename NonScalar, typename Result = SushiSYCL::Api::SingleFloatGroup<NonScalar>>   \
    [[nodiscard]] Result name(const NonScalar& x) noexcept                                         \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x);    \
    }

/// @brief Declares @p name of two `float` and of several pairs.
#define SUSHISYCL_FAST_OF_2(name, Function)                                                        \
    template <typename = void>                                                                     \
    [[nodiscard]] float name(float x, float y) noexcept                                            \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Function{}(x, y);                                            \
    }                                                                                              \
    template <typename NonScalar1, typename NonScalar2,                                            \
              typename Result = SushiSYCL::Api::SingleFloatGroup<NonScalar1, NonScalar2>>          \
    [[nodiscard]] Result name(const NonScalar1& x, const NonScalar2& y) noexcept                   \
    {                                                                                              \
        return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Function{}, x, y); \
    }

        /// @brief Holds the functions whose accuracy the device chooses; here it is the usual one.
        namespace native
        {
            SUSHISYCL_FAST_OF_1(cos, Cos)
            SUSHISYCL_FAST_OF_1(exp, Exp)
            SUSHISYCL_FAST_OF_1(exp10, Exp10)
            SUSHISYCL_FAST_OF_1(exp2, Exp2)
            SUSHISYCL_FAST_OF_1(log, Log)
            SUSHISYCL_FAST_OF_1(log10, Log10)
            SUSHISYCL_FAST_OF_1(log2, Log2)
            SUSHISYCL_FAST_OF_1(recip, Recip)
            SUSHISYCL_FAST_OF_1(rsqrt, Rsqrt)
            SUSHISYCL_FAST_OF_1(sin, Sin)
            SUSHISYCL_FAST_OF_1(sqrt, Sqrt)
            SUSHISYCL_FAST_OF_1(tan, Tan)
            SUSHISYCL_FAST_OF_2(divide, Divide)
            SUSHISYCL_FAST_OF_2(powr, Powr)
        } // namespace native

#undef SUSHISYCL_FAST_OF_1
#undef SUSHISYCL_FAST_OF_2
    } // namespace sushisycl_v0
} // namespace sycl
