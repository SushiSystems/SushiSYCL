/**************************************************************************/
/* group_needs.hpp                                                        */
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
 * @file group_needs.hpp
 * @brief Declares GroupNeeds, which work-groups a kernel may be launched with.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/work_size.hpp>

namespace SushiSYCL
{
    /// @brief Says which work-groups a kernel takes; a 0 allows any number.
    struct GroupNeeds
    {
            int dimensions = 0;               /**< Counts the dimensions the sizes speak of. */
            WorkSize size{{0, 0, 0}};         /**< Fixes the work-items of a group. */
            WorkSize largest_size{{0, 0, 0}}; /**< Limits them per dimension. */
            std::uint64_t largest_count = 0;  /**< Limits all of them. */
            bool runs_together = false;       /**< Says that the groups wait for each other. */

            /// @brief Returns whether the kernel fixes the size of its groups.
            [[nodiscard]] constexpr bool fixes_size() const noexcept
            {
                return !size.is_empty();
            }

            /// @brief Returns whether the kernel may run in groups of @p local work-items.
            [[nodiscard]] constexpr bool takes(const WorkSize& local) const noexcept
            {
                for (int dimension = 0; dimension < 3; ++dimension)
                {
                    const std::uint64_t count = local.counts[dimension];
                    const std::uint64_t largest = largest_size.counts[dimension];
                    if ((fixes_size() && count != size.counts[dimension]) ||
                        (largest != 0 && count > largest))
                    {
                        return false;
                    }
                }
                // Three counts of a group a device can run multiply to less than 64 bits hold.
                return largest_count == 0 ||
                       local.counts[0] * local.counts[1] * local.counts[2] <= largest_count;
            }
    };
} // namespace SushiSYCL
