/**************************************************************************/
/* nd_item.hpp                                                            */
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
 * @file nd_item.hpp
 * @brief Declares the place of a work-item in a launch with work-groups.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/index_space/device_event.hpp>
#include <SushiSYCL/index_space/group.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/index_space/sub_group.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds the place of a work-item in its work-group and in the whole launch.
        template <int Dimensions = 1>
        class nd_item
        {
            public:
                static constexpr int dimensions = Dimensions;

                /// @brief Is the work-item at @p local of the group @p place among @p groups; the launch
                /// makes them.
                constexpr nd_item(const nd_range<Dimensions>& extent,
                                  const range<Dimensions>& groups, const id<Dimensions>& place,
                                  const id<Dimensions>& local) noexcept
                    : extent_(extent), groups_(groups), group_(place), local_(local)
                {
                }

                /// @brief Returns the place of the work-item in the launch.
                [[nodiscard]] constexpr id<Dimensions> get_global_id() const noexcept
                {
                    id<Dimensions> place;
                    for (int dimension = 0; dimension < Dimensions; ++dimension)
                    {
                        place[dimension] = get_global_id(dimension);
                    }
                    return place;
                }

                /// @brief Returns the index of the work-item in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_global_id(int dimension) const noexcept
                {
                    return group_[dimension] * get_local_range(dimension) + local_[dimension];
                }

                /// @brief Returns the number of work-items before this one, the last dimension fastest.
                [[nodiscard]] constexpr std::size_t get_global_linear_id() const noexcept
                {
                    return SushiSYCL::Api::linear_index(get_global_id(), get_global_range());
                }

                /// @brief Returns the place of the work-item in its group.
                [[nodiscard]] constexpr id<Dimensions> get_local_id() const noexcept
                {
                    return local_;
                }

                /// @brief Returns the index of the work-item in dimension @p dimension of its group.
                [[nodiscard]] constexpr std::size_t get_local_id(int dimension) const noexcept
                {
                    return local_[dimension];
                }

                /// @brief Returns the number of work-items of the group before this one.
                [[nodiscard]] constexpr std::size_t get_local_linear_id() const noexcept
                {
                    return SushiSYCL::Api::linear_index(local_, get_local_range());
                }

                /// @brief Returns the work-group.
                [[nodiscard]] constexpr group<Dimensions> get_group() const noexcept
                {
                    return {extent_, groups_, group_, local_};
                }

                /// @brief Returns the index of the work-group in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_group(int dimension) const noexcept
                {
                    return group_[dimension];
                }

                /// @brief Returns the number of work-groups before the one of this work-item.
                [[nodiscard]] constexpr std::size_t get_group_linear_id() const noexcept
                {
                    return SushiSYCL::Api::linear_index(group_, get_group_range());
                }

                /// @brief Copies as `group::async_work_group_copy` does.
                template <typename To, typename From>
                device_event async_work_group_copy(To destination, From source, std::size_t count,
                                                   std::size_t stride = 1) const
                {
                    return get_group().async_work_group_copy(destination, source, count, stride);
                }

                /// @brief Waits as `group::wait_for` does.
                template <typename... Events>
                void wait_for(Events... copies) const
                {
                    get_group().wait_for(copies...);
                }

                /// @brief Returns the sub-group.
                [[nodiscard]] constexpr sub_group get_sub_group() const noexcept
                {
                    return {};
                }

                /// @brief Returns the number of work-groups.
                [[nodiscard]] constexpr range<Dimensions> get_group_range() const noexcept
                {
                    return groups_;
                }

                /// @brief Returns the number of work-groups in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_group_range(int dimension) const noexcept
                {
                    return get_group_range()[dimension];
                }

                /// @brief Returns the number of work-items of the launch.
                [[nodiscard]] constexpr range<Dimensions> get_global_range() const noexcept
                {
                    return extent_.get_global_range();
                }

                /// @brief Returns the size of the launch in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_global_range(int dimension) const noexcept
                {
                    return get_global_range()[dimension];
                }

                /// @brief Returns the number of work-items of a work-group.
                [[nodiscard]] constexpr range<Dimensions> get_local_range() const noexcept
                {
                    return extent_.get_local_range();
                }

                /// @brief Returns the size of a work-group in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_local_range(int dimension) const noexcept
                {
                    return get_local_range()[dimension];
                }

                /// @brief Returns the size of the launch and of its work-groups.
                [[nodiscard]] constexpr nd_range<Dimensions> get_nd_range() const noexcept
                {
                    return extent_;
                }

                friend constexpr bool operator==(const nd_item& left, const nd_item& right) noexcept
                {
                    return left.extent_ == right.extent_ && left.group_ == right.group_ &&
                           left.local_ == right.local_;
                }

                friend constexpr bool operator!=(const nd_item& left, const nd_item& right) noexcept
                {
                    return !(left == right);
                }

            private:
                nd_range<Dimensions> extent_;
                range<Dimensions> groups_;
                id<Dimensions> group_;
                id<Dimensions> local_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
