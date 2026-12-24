/**************************************************************************/
/* launch_groups.hpp                                                      */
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
 * @file launch_groups.hpp
 * @brief Turns a launch into the grid of work-groups a GPU runs.
 * @author Mustafa Garip
 * @see modules/backend/launch_groups/README.md
 */

#pragma once

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Holds a grid of equal work-groups; the last dimension varies fastest.
    struct LaunchGroups
    {
            std::array<std::uint64_t, 3> counts{}; /**< Counts the groups. */
            std::array<std::uint64_t, 3> sizes{};  /**< Counts the work-items of a group. */

            /// @brief Returns whether no work-item runs.
            [[nodiscard]] constexpr bool is_empty() const noexcept
            {
                return counts[0] == 0 || counts[1] == 0 || counts[2] == 0;
            }
    };

    /// @brief Holds what the launch call of a driver takes per dimension.
    struct GridLimits
    {
            std::array<std::uint64_t, 3> counts{}; /**< Limits the groups. */
            std::array<std::uint64_t, 3> items{};  /**< Limits the work-items of all groups. */
    };

    /**
     * @brief Returns the groups in which a GPU runs @p launch.
     *
     * A plain range becomes one dimension of full groups. The entry point of the kernel leaves out
     * the items past the end of the range.
     */
    [[nodiscard]] constexpr LaunchGroups launch_groups(const KernelLaunch& launch) noexcept
    {
        const std::array<std::uint64_t, 3>& global = launch.global_range;
        const std::array<std::uint64_t, 3>& local = launch.local_range;
        if (has_work_groups(launch))
        {
            return {{global[0] / local[0], global[1] / local[1], global[2] / local[2]}, local};
        }
        const std::uint64_t items = global[0] * global[1] * global[2];
        const std::uint64_t size =
            std::clamp<std::uint64_t>(items, 1, std::uint64_t{K_GPU_RANGE_GROUP_SIZE});
        return {{1, 1, items / size + (items % size == 0 ? 0 : 1)}, {1, 1, size}};
    }

    /// @brief Returns whether @p groups keep to @p limits in every dimension.
    [[nodiscard]] constexpr bool is_within(const LaunchGroups& groups,
                                           const GridLimits& limits) noexcept
    {
        for (std::size_t dimension = 0; dimension < groups.counts.size(); ++dimension)
        {
            // The limit is divided, since the product could overflow.
            if (groups.counts[dimension] > limits.counts[dimension] ||
                groups.counts[dimension] > limits.items[dimension] / groups.sizes[dimension])
            {
                return false;
            }
        }
        return true;
    }

    /**
     * @brief Returns @p groups as a device of @p limits takes them, or nothing.
     *
     * When there are more of them in a dimension than the device takes, all stand in the last one.
     * The entry point of the kernel finds the indices of a group in its number there.
     * @pre There is a group.
     */
    [[nodiscard]] constexpr std::optional<LaunchGroups>
    fitting_groups(const LaunchGroups& groups, const GridLimits& limits) noexcept
    {
        if (is_within(groups, limits))
        {
            return groups;
        }
        LaunchGroups line{{1, 1, 1}, groups.sizes};
        for (const std::uint64_t count : groups.counts)
        {
            // The limit is divided, since the product could overflow.
            if (count > limits.counts[2] / line.counts[2])
            {
                return std::nullopt;
            }
            line.counts[2] *= count;
        }
        return is_within(line, limits) ? std::optional(line) : std::nullopt;
    }
} // namespace SushiSYCL::Runtime
