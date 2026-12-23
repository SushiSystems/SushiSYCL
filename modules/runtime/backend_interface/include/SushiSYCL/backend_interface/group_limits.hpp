/**************************************************************************/
/* group_limits.hpp                                                       */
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
 * @file group_limits.hpp
 * @brief Declares how large the work-groups of a device may be, and the check of a launch.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Says how large a work-group may be; without a limit it may have any size.
    struct GroupLimits
    {
            /// @brief Is more than any group holds.
            static constexpr std::uint64_t K_NO_LIMIT = ~std::uint64_t{0};

            std::uint64_t items = K_NO_LIMIT; /**< Limits the work-items of a group. */
            std::array<std::uint64_t, 3> sizes{
                K_NO_LIMIT, K_NO_LIMIT,
                K_NO_LIMIT}; /**< Limits them per dimension; the last varies fastest. */
    };

    /// @brief Returns whether the work-groups of @p launch divide its range and keep to @p limits;
    /// groups the backend chooses always fit.
    [[nodiscard]] constexpr bool has_fitting_groups(const KernelLaunch& launch,
                                                    const GroupLimits& limits) noexcept
    {
        bool fits = true;
        std::uint64_t room = limits.items;
        for (std::size_t dimension = 0; dimension < limits.sizes.size(); ++dimension)
        {
            const std::uint64_t local = launch.local_range[dimension];
            if (local == 0 || local > room || local > limits.sizes[dimension] ||
                launch.global_range[dimension] % local != 0)
            {
                fits = false;
                break;
            }
            // The room is divided, since a product of the sizes could overflow.
            room /= local;
        }
        return fits || !has_work_groups(launch);
    }
} // namespace SushiSYCL::Runtime
