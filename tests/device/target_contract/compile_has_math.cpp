/**************************************************************************/
/* compile_has_math.cpp                                                   */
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
 * @file compile_has_math.cpp
 * @brief Checks which targets compute for `float`, `double` and 16-bit numbers.
 * @author Mustafa Garip
 * @see tests/device/target_contract/README.md
 */

#include <SushiSYCL/target_contract/has_math.hpp>

#include <cstdint>

#include "math_primitives.hpp"

namespace TargetIntrinsicsChecks
{
    /// @brief Widens a 16-bit number to a type that is not `float`.
    struct WideningToDouble : Math
    {
            static double widen_half(std::uint16_t bits);
            static std::uint16_t narrow_to_half(float value);
            static std::uint16_t narrow_to_half(double value);
    };
} // namespace TargetIntrinsicsChecks

static_assert(SushiSYCL::has_math_of_v<TargetIntrinsicsChecks::Math, float>);
static_assert(SushiSYCL::has_math_of_v<TargetIntrinsicsChecks::Math, double>);
static_assert(!SushiSYCL::has_math_of_v<int, float>);

static_assert(SushiSYCL::has_half_conversions_v<TargetIntrinsicsChecks::MathAndHalf>);
static_assert(!SushiSYCL::has_half_conversions_v<TargetIntrinsicsChecks::Math>);
static_assert(!SushiSYCL::has_half_conversions_v<TargetIntrinsicsChecks::WideningToDouble>);

static_assert(SushiSYCL::has_math_v<TargetIntrinsicsChecks::MathAndHalf>);
static_assert(!SushiSYCL::has_math_v<TargetIntrinsicsChecks::Math>);
