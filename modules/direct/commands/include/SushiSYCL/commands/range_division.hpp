/**************************************************************************/
/* range_division.hpp                                                     */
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
 * @file range_division.hpp
 * @brief Declares how a range is cut into work-groups that keep a device busy.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /// @brief Says how a device wants a range to be cut whose groups the program leaves open.
    struct RangeDivision
    {
            std::uint64_t group_size = 1;  /**< Counts the work-items of a group. */
            std::uint64_t group_count = 1; /**< Counts the groups that keep the device busy. */

            /// @brief Returns how many groups serve @p items, at least one.
            [[nodiscard]] constexpr std::uint64_t groups_for(std::uint64_t items) const noexcept
            {
                const std::uint64_t full = items / group_size + (items % group_size != 0 ? 1 : 0);
                const std::uint64_t most = full < group_count ? full : group_count;
                return most == 0 ? 1 : most;
            }
    };
} // namespace SushiSYCL
