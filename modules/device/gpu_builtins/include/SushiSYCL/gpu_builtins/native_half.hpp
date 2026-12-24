/**************************************************************************/
/* native_half.hpp                                                        */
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
 * @file native_half.hpp
 * @brief Declares how a GPU converts 16-bit floating-point numbers.
 * @author Mustafa Garip
 * @see modules/device/gpu_builtins/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::GpuBuiltins
{
    /// @brief Converts between the bits of an IEEE 754 binary16 number and wider numbers with the
    /// instructions of the device.
    struct NativeHalf
    {
            /// @brief Returns the number that has the bits @p bits.
            [[nodiscard]] static constexpr float widen_half(std::uint16_t bits) noexcept
            {
                return static_cast<float>(__builtin_bit_cast(_Float16, bits));
            }

            /// @brief Returns the bits of the number nearest to @p value, the even one of two.
            [[nodiscard]] static constexpr std::uint16_t narrow_to_half(float value) noexcept
            {
                return __builtin_bit_cast(std::uint16_t, static_cast<_Float16>(value));
            }

            /// @brief Returns the bits of the number nearest to @p value, rounded once.
            [[nodiscard]] static constexpr std::uint16_t narrow_to_half(double value) noexcept
            {
                return __builtin_bit_cast(std::uint16_t, static_cast<_Float16>(value));
            }
    };
} // namespace SushiSYCL::GpuBuiltins
