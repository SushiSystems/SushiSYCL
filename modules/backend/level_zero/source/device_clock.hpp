/**************************************************************************/
/* device_clock.hpp                                                       */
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
 * @file device_clock.hpp
 * @brief Turns the ticks of a device's timer into time.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Holds how fast a device's timer counts and after how many bits it starts again.
    struct DeviceClock
    {
            std::uint64_t frequency = 1; /**< Counts the ticks of a second. */
            std::uint32_t bits = 64;     /**< Counts the bits of the timer. */

            /// @brief Returns the milliseconds from @p start to @p end, which are less than half a
            /// round of the timer apart; negative when @p end came first.
            [[nodiscard]] double milliseconds(std::uint64_t start, std::uint64_t end) const noexcept
            {
                const std::uint32_t unused = bits < 64 ? 64 - bits : 0;
                // The top bit of the timer becomes the sign of the difference.
                const auto ticks = static_cast<std::int64_t>((end - start) << unused) >> unused;
                return static_cast<double>(ticks) * 1000.0 / static_cast<double>(frequency);
            }
    };
} // namespace SushiSYCL::LevelZeroBackend
