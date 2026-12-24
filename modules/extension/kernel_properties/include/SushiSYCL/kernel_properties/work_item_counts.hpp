/**************************************************************************/
/* work_item_counts.hpp                                                   */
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
 * @file work_item_counts.hpp
 * @brief Declares WorkItemCounts, the numbers of a property that sizes work-groups.
 * @author Mustafa Garip
 * @see modules/extension/kernel_properties/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/commands/work_size.hpp>

namespace SushiSYCL::Extension
{
    /// @brief Holds one count of work-items per dimension of a work-group.
    template <std::size_t... Counts>
    struct WorkItemCounts
    {
            static_assert(sizeof...(Counts) >= 1 && sizeof...(Counts) <= 3,
                          "A work-group has one, two or three dimensions.");
            static_assert(((Counts > 0) && ...), "A work-group has work-items.");

            /// @brief Counts the dimensions.
            static constexpr int K_DIMENSIONS = static_cast<int>(sizeof...(Counts));

            /// @brief Returns the count of the dimension @p dimension, as `sycl::range` does.
            [[nodiscard]] constexpr std::size_t operator[](int dimension) const noexcept
            {
                constexpr std::size_t counts[] = {Counts...};
                return counts[dimension];
            }

            /// @brief Returns the counts as the size of a launch.
            [[nodiscard]] static constexpr WorkSize work_size() noexcept
            {
                constexpr std::size_t counts[] = {Counts...};
                WorkSize size;
                for (int dimension = 0; dimension < K_DIMENSIONS; ++dimension)
                {
                    size.counts[3 - K_DIMENSIONS + dimension] = counts[dimension];
                }
                return size;
            }
    };

    /// @brief Notes in @p dimensions that a property speaks of groups of @p Counts dimensions.
    template <typename Counts>
    constexpr void note_dimensions(int& dimensions) noexcept
    {
        dimensions =
            dimensions == 0 || dimensions == Counts::K_DIMENSIONS ? Counts::K_DIMENSIONS : -1;
    }
} // namespace SushiSYCL::Extension
