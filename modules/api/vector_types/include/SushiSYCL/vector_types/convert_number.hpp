/**************************************************************************/
/* convert_number.hpp                                                     */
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
 * @file convert_number.hpp
 * @brief Converts a number to another type with a rounding of the caller's choice.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/target_functions.hpp>
#include <SushiSYCL/vector_types/rounding_mode.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns @p value rounded to a whole number.
    template <sycl::rounding_mode Mode, typename Number>
    [[nodiscard]] Number round_to_whole(Number value) noexcept
    {
        if constexpr (Mode == sycl::rounding_mode::rte)
        {
            return DeviceMath::Rint{}(value);
        }
        else if constexpr (Mode == sycl::rounding_mode::rtp)
        {
            return DeviceMath::Ceil{}(value);
        }
        else if constexpr (Mode == sycl::rounding_mode::rtn)
        {
            return DeviceMath::Floor{}(value);
        }
        else
        {
            return DeviceMath::Trunc{}(value);
        }
    }

    /// @brief Compares the number @p nearest with the @p exact one it stands for.
    /// @return A positive number when it is larger, a negative one when it is smaller, else 0.
    template <typename Float, typename Number>
    [[nodiscard]] constexpr int compare_rounded(Float nearest, Number exact) noexcept
    {
        const auto rounded = static_cast<double>(nearest);
        if constexpr (DeviceMath::is_float_v<Number>)
        {
            const auto wanted = static_cast<double>(exact);
            return static_cast<int>(rounded > wanted) - static_cast<int>(rounded < wanted);
        }
        else
        {
            // The first number past the type is a power of two, which every format here holds.
            constexpr int K_DIGITS =
                static_cast<int>(sizeof(Number) * 8) - (std::is_signed_v<Number> ? 1 : 0);
            constexpr double K_END = static_cast<double>(1ULL << (K_DIGITS - 1)) * 2;
            if (rounded >= K_END)
            {
                return 1;
            }
            if (rounded < -K_END)
            {
                return -1;
            }
            const auto back = static_cast<Number>(rounded);
            return static_cast<int>(back > exact) - static_cast<int>(back < exact);
        }
    }

    /// @brief Returns the @p Float beside @p value that @p Mode asks for.
    template <typename Float, sycl::rounding_mode Mode, typename Number>
    [[nodiscard]] constexpr Float round_to_float(Number value) noexcept
    {
        const auto nearest = static_cast<Float>(value);
        if constexpr (Mode == sycl::rounding_mode::automatic || Mode == sycl::rounding_mode::rte)
        {
            return nearest;
        }
        else
        {
            const int error = compare_rounded(nearest, value);
            const bool is_too_large = Mode == sycl::rounding_mode::rtn ||
                                      (Mode == sycl::rounding_mode::rtz && value > Number(0));
            if (is_too_large ? error <= 0 : error >= 0)
            {
                return nearest;
            }
            constexpr Float K_INFINITY =
                DeviceMath::number_of<Float>(DeviceMath::FloatFormat<Float>::K_EXPONENT);
            return DeviceMath::Nextafter{}(nearest, is_too_large ? -K_INFINITY : K_INFINITY);
        }
    }

    /**
     * @brief Returns @p value as a @p To.
     *
     * @tparam Mode Says how a number that @p To does not hold is rounded.
     * @pre The rounded number is within the range of an integer @p To.
     */
    template <typename To, sycl::rounding_mode Mode, typename From>
    [[nodiscard]] constexpr To convert_number(From value) noexcept
    {
        if constexpr (std::is_same_v<To, From>)
        {
            return value;
        }
        else if constexpr (std::is_same_v<From, std::byte>)
        {
            return convert_number<To, Mode>(static_cast<unsigned char>(value));
        }
        else if constexpr (DeviceMath::is_float_v<To>)
        {
            return round_to_float<To, Mode>(value);
        }
        else if constexpr (DeviceMath::is_float_v<From> && !std::is_same_v<To, bool>)
        {
            return static_cast<To>(round_to_whole<Mode>(DeviceMath::widened(value)));
        }
        else
        {
            return static_cast<To>(value);
        }
    }
} // namespace SushiSYCL::Api
