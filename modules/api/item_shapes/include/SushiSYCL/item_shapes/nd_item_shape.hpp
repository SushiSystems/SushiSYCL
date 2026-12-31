/**************************************************************************/
/* nd_item_shape.hpp                                                      */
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
 * @file nd_item_shape.hpp
 * @brief Declares the shape of a launch with work-groups.
 * @author Mustafa Garip
 * @see modules/api/item_shapes/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/commands/call_kernel.hpp>
#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/item_shapes/work_size_of.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL::Api
{
    /// @brief Calls a kernel with the `sycl::nd_item` of each work-item of a launch.
    template <int Dimensions>
    class NdItemShape final
    {
        public:
            /// @brief Spans @p extent.
            explicit constexpr NdItemShape(const sycl::nd_range<Dimensions>& extent) noexcept
                : extent_(extent), groups_(groups_of(extent))
            {
            }

            /// @brief Returns the number of work-items per dimension.
            [[nodiscard]] constexpr WorkSize global_size() const noexcept
            {
                return work_size_of(extent_.get_global_range());
            }

            /// @brief Returns the number of work-items of a group per dimension.
            [[nodiscard]] constexpr WorkSize local_size() const noexcept
            {
                return work_size_of(extent_.get_local_range());
            }

            /// @brief Returns the number of groups per dimension.
            [[nodiscard]] constexpr WorkSize group_counts() const noexcept
            {
                return work_size_of(groups_);
            }

            /// @brief Calls @p kernel with the work-item at @p place.
            template <typename Kernel>
            [[gnu::always_inline]] constexpr auto run_item(const Kernel& kernel,
                                                           const WorkItemPlace& place) const
                -> std::void_t<decltype(kernel(declared_value<sycl::nd_item<Dimensions>>()))>
            {
                sycl::id<Dimensions> group;
                sycl::id<Dimensions> local;
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    const int position = 3 - Dimensions + dimension;
                    group[dimension] = static_cast<std::size_t>(place.group[position]);
                    local[dimension] = static_cast<std::size_t>(place.local[position]);
                }
                call_kernel(kernel,
                            sycl::nd_item<Dimensions>(extent_for<Kernel>(), groups_, group, local));
            }

        private:
            /// @brief Returns the number of groups of @p extent, and 0 where a group has no work-item.
            [[nodiscard]] static constexpr sycl::range<Dimensions>
            groups_of(const sycl::nd_range<Dimensions>& extent) noexcept
            {
                sycl::range<Dimensions> groups = extent.get_global_range();
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    const std::size_t size = extent.get_local_range()[dimension];
                    groups[dimension] = size == 0 ? 0 : groups[dimension] / size;
                }
                return groups;
            }

            /// @brief Returns the extent, whose groups have a constant size when @p Kernel fixes it.
            template <typename Kernel>
            [[nodiscard]] constexpr sycl::nd_range<Dimensions> extent_for() const noexcept
            {
                constexpr GroupNeeds groups = KernelNeeds<Kernel>::K_GROUPS;
                static_assert(groups.dimensions == 0 || groups.dimensions == Dimensions,
                              "A kernel fixes the size of its groups in the dimensions it is "
                              "launched with.");
                sycl::range<Dimensions> local = extent_.get_local_range();
                if constexpr (groups.fixes_size())
                {
                    for (int dimension = 0; dimension < Dimensions; ++dimension)
                    {
                        local[dimension] = static_cast<std::size_t>(
                            groups.size.counts[3 - Dimensions + dimension]);
                    }
                }
                return {extent_.get_global_range(), local};
            }

            sycl::nd_range<Dimensions> extent_;
            sycl::range<Dimensions> groups_;
    };
} // namespace SushiSYCL::Api
