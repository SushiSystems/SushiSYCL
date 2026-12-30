/**************************************************************************/
/* gpu_range_group.hpp                                                    */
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
 * @file gpu_range_group.hpp
 * @brief Says in which groups a GPU runs a plain range.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /// @brief Counts the work-items of such a group: `K_RANGE_GROUP_SIZE` of every GPU target. The
    /// plugins launch groups of this size.
    inline constexpr std::uint32_t K_GPU_RANGE_GROUP_SIZE = 256;

    /**
     * @brief Counts the work-items of each group in which a GPU runs a plain range of @p items.
     *
     * A range smaller than a group runs in one of its own size, and any other in full groups.
     * @return One or more, also for a range without a work-item.
     */
    [[nodiscard]] constexpr std::uint64_t range_group_size(std::uint64_t items) noexcept
    {
        if (items == 0)
        {
            return 1;
        }
        return items < K_GPU_RANGE_GROUP_SIZE ? items : K_GPU_RANGE_GROUP_SIZE;
    }

    /// @brief Returns whether a GPU runs a plain range of @p items with no work-item past its end.
    [[nodiscard]] constexpr bool fills_range_groups(std::uint64_t items) noexcept
    {
        return items % range_group_size(items) == 0;
    }
} // namespace SushiSYCL
