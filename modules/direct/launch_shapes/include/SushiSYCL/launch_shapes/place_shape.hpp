/**************************************************************************/
/* place_shape.hpp                                                        */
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
 * @file place_shape.hpp
 * @brief Declares the shape of a launch whose kernel takes the bare place of a work-item.
 * @author Mustafa Garip
 * @see modules/direct/launch_shapes/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/call_kernel.hpp>
#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL
{
    /// @brief Calls a kernel with the `WorkItemPlace` of each work-item of its groups.
    class PlaceShape final
    {
        public:
            /// @brief Cuts @p global work-items into groups of @p local.
            constexpr PlaceShape(const WorkSize& global, const WorkSize& local) noexcept
                : global_(global), local_(local)
            {
                for (int dimension = 0; dimension < 3; ++dimension)
                {
                    const std::uint64_t size = local.counts[dimension];
                    groups_.counts[dimension] = size == 0 ? 0 : global.counts[dimension] / size;
                }
            }

            /// @brief Returns the number of work-items per dimension.
            [[nodiscard]] constexpr WorkSize global_size() const noexcept
            {
                return global_;
            }

            /// @brief Returns the number of work-items of a group per dimension.
            [[nodiscard]] constexpr WorkSize local_size() const noexcept
            {
                return local_;
            }

            /// @brief Returns the number of groups per dimension.
            [[nodiscard]] constexpr WorkSize group_counts() const noexcept
            {
                return groups_;
            }

            /// @brief Calls @p kernel with @p place.
            template <typename Kernel>
            [[gnu::always_inline]] constexpr auto run_item(const Kernel& kernel,
                                                           const WorkItemPlace& place) const
                -> std::void_t<decltype(kernel(declared_value<const WorkItemPlace&>()))>
            {
                call_kernel(kernel, place);
            }

        private:
            WorkSize global_;
            WorkSize local_;
            WorkSize groups_;
    };
} // namespace SushiSYCL
