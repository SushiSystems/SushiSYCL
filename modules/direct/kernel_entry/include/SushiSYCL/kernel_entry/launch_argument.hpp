/**************************************************************************/
/* launch_argument.hpp                                                    */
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
 * @file launch_argument.hpp
 * @brief Declares the one parameter of every kernel.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/is_launch_shape.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL
{
    /// @brief Returns whether no launch of @p Shape has a work-item past the end of its range.
    template <typename Shape>
    [[nodiscard]] constexpr bool always_fills_range_groups() noexcept
    {
        // A shape without a member has the same size in every launch.
        if constexpr (std::is_empty_v<Shape>)
        {
            return fills_range_groups(Shape{}.global_size().item_count());
        }
        else
        {
            return false;
        }
    }

    /// @brief Holds the shape of a launch and its kernel, and runs one work-item of it.
    template <typename Shape, typename Kernel>
    struct LaunchArgument
    {
            /// @brief Says whether the work-items stand in work-groups the launch sizes.
            static constexpr bool K_HAS_WORK_GROUPS = runs_group_items_v<Shape, Kernel>;

            /// @brief Says whether no launch has a work-item past the end of its range.
            static constexpr bool K_ALWAYS_FILLS_GROUPS = always_fills_range_groups<Shape>();

            /// @brief Says what the kernel asks of its launch.
            using Needs = KernelNeeds<Kernel>;

            Shape shape;   /**< Turns indices into what the kernel receives. */
            Kernel kernel; /**< Holds the kernel with its captures. */

            /// @brief Runs the work-item at the three indices, the slowest dimension first.
            [[gnu::always_inline]] void operator()(std::uint64_t slice, std::uint64_t row,
                                                   std::uint64_t column) const
            {
                shape.run_item(kernel, slice, row, column);
            }

            /// @brief Runs the work-item at @p place.
            [[gnu::always_inline]] void operator()(const WorkItemPlace& place) const
            {
                shape.run_item(kernel, place);
            }
    };
} // namespace SushiSYCL
