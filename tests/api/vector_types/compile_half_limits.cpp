/**************************************************************************/
/* compile_half_limits.cpp                                                */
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
 * @file compile_half_limits.cpp
 * @brief Checks the limits of `sycl::half`.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/half_limits.hpp>

#include <limits>

#include <SushiSYCL/vector_types/half.hpp>

namespace HalfLimitsChecks
{
    using sycl::half;
    using Limits = std::numeric_limits<half>;

    static_assert(Limits::is_specialized && Limits::is_iec559 && Limits::is_signed);
    static_assert((Limits::max)() == half(65504.0F) && Limits::lowest() == half(-65504.0F));
    static_assert((Limits::min)() == half(0x1p-14F) && Limits::denorm_min() == half(0x1p-24F));
    static_assert(half(1.0F) + Limits::epsilon() > half(1.0F));
    static_assert(half(1.0F) + Limits::epsilon() / half(2.0F) == half(1.0F));
    static_assert(Limits::round_error() == half(0.5F));
    static_assert(Limits::infinity() > (Limits::max)());
    static_assert(Limits::quiet_NaN() != Limits::quiet_NaN());
    static_assert(Limits::signaling_NaN() != Limits::signaling_NaN());

    // The number after the largest one would be 2 to the power max_exponent.
    static_assert(half(0x1p15F) < (Limits::max)() && half(0x1p16F) == Limits::infinity());
    static_assert(Limits::max_exponent == 16 && Limits::min_exponent == -13 &&
                  Limits::digits == 11);
    static_assert(Limits::digits10 == (Limits::digits - 1) * 301 / 1000);
} // namespace HalfLimitsChecks
