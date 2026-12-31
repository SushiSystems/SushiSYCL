/**************************************************************************/
/* work_size.hpp                                                          */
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
 * @file work_size.hpp
 * @brief Declares the number of work-items in each dimension of a launch.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /**
     * @brief Counts work-items or groups per dimension; the last dimension varies fastest.
     *
     * A launch of fewer than three dimensions fills the last entries and holds 1 in the others.
     */
    struct WorkSize
    {
            std::uint64_t counts[3] = {1, 1, 1}; /**< Holds one count per dimension. */

            /// @brief Returns whether there is no work-item.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return counts[0] == 0 || counts[1] == 0 || counts[2] == 0;
            }

            /// @brief Returns how many work-items there are.
            [[nodiscard]] constexpr std::uint64_t item_count() const noexcept
            {
                return counts[0] * counts[1] * counts[2];
            }
    };
} // namespace SushiSYCL
