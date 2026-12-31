/**************************************************************************/
/* group.hpp                                                              */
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
 * @file group.hpp
 * @brief Declares the work-group of a work-item.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/index_space/device_event.hpp>
#include <SushiSYCL/index_space/group_copy.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/index_space/nd_range.hpp>
#include <SushiSYCL/index_space/range.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <int Dimensions>
        class nd_item;

        /// @brief Is the work-group of the calling work-item, which `nd_item::get_group` returns.
        template <int Dimensions = 1>
        class group
        {
            public:
                using id_type = id<Dimensions>;
                using range_type = range<Dimensions>;
                using linear_id_type = std::size_t;
                static constexpr int dimensions = Dimensions;
                static constexpr memory_scope fence_scope = memory_scope::work_group;

                /// @brief Returns the place of the group among the groups.
                [[nodiscard]] constexpr id<Dimensions> get_group_id() const noexcept
                {
                    return group_;
                }

                /// @brief Returns the index of the group in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_group_id(int dimension) const noexcept
                {
                    return group_[dimension];
                }

                /// @brief Returns the index of the group in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t operator[](int dimension) const noexcept
                {
                    return group_[dimension];
                }

                /// @brief Returns the number of groups before this one, the last dimension fastest.
                [[nodiscard]] constexpr std::size_t get_group_linear_id() const noexcept
                {
                    return SushiSYCL::Api::linear_index(group_, get_group_range());
                }

                /// @brief Returns the place of the calling work-item in the group.
                [[nodiscard]] constexpr id<Dimensions> get_local_id() const noexcept
                {
                    return local_;
                }

                /// @brief Returns the index of the work-item in dimension @p dimension of the group.
                [[nodiscard]] constexpr std::size_t get_local_id(int dimension) const noexcept
                {
                    return local_[dimension];
                }

                /// @brief Returns the number of work-items of the group before the calling one.
                [[nodiscard]] constexpr std::size_t get_local_linear_id() const noexcept
                {
                    return SushiSYCL::Api::linear_index(local_, get_local_range());
                }

                /// @brief Returns the number of groups.
                [[nodiscard]] constexpr range<Dimensions> get_group_range() const noexcept
                {
                    return groups_;
                }

                /// @brief Returns the number of groups in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_group_range(int dimension) const noexcept
                {
                    return get_group_range()[dimension];
                }

                /// @brief Returns the number of groups as one number.
                [[nodiscard]] constexpr std::size_t get_group_linear_range() const noexcept
                {
                    return get_group_range().size();
                }

                /// @brief Returns the number of work-items of the group.
                [[nodiscard]] constexpr range<Dimensions> get_local_range() const noexcept
                {
                    return extent_.get_local_range();
                }

                /// @brief Returns the size of the group in dimension @p dimension.
                [[nodiscard]] constexpr std::size_t get_local_range(int dimension) const noexcept
                {
                    return get_local_range()[dimension];
                }

                /// @brief Returns the number of work-items of the group as one number.
                [[nodiscard]] constexpr std::size_t get_local_linear_range() const noexcept
                {
                    return get_local_range().size();
                }

                /// @brief Returns the size of the largest group of the launch; all have the same.
                [[nodiscard]] constexpr range<Dimensions> get_max_local_range() const noexcept
                {
                    return get_local_range();
                }

                /// @brief Returns whether the calling work-item is the first of the group.
                [[nodiscard]] constexpr bool leader() const noexcept
                {
                    return get_local_linear_id() == 0;
                }

                /**
                 * @brief Copies @p count elements between local memory and that of the device.
                 *
                 * Every work-item of the group calls this with the same arguments and copies a part.
                 *
                 * @param stride Counts the places between elements in the memory of the device.
                 * @return What `wait_for` takes before a work-item uses the copy.
                 */
                template <typename To, typename From>
                device_event async_work_group_copy(To destination, From source, std::size_t count,
                                                   std::size_t stride = 1) const
                {
                    SushiSYCL::Api::copy_part(destination, source, count, stride,
                                              get_local_linear_id(), get_local_linear_range());
                    return {};
                }

                /// @brief Waits until the copies behind @p copies are done.
                /// @pre Every work-item of the group calls this.
                template <typename... Events>
                void wait_for(Events... /*copies*/) const
                {
                    static_assert((std::is_same_v<Events, device_event> && ...),
                                  "A group waits for its own copies.");
                    device_event().wait();
                }

                friend constexpr bool operator==(const group& left, const group& right) noexcept
                {
                    return left.extent_ == right.extent_ && left.group_ == right.group_;
                }

                friend constexpr bool operator!=(const group& left, const group& right) noexcept
                {
                    return !(left == right);
                }

            private:
                friend class nd_item<Dimensions>;

                /// @brief Is the group at @p place among the @p groups of @p extent, seen by the
                /// work-item at @p local.
                constexpr group(const nd_range<Dimensions>& extent,
                                const range<Dimensions>& groups, const id<Dimensions>& place,
                                const id<Dimensions>& local) noexcept
                    : extent_(extent), groups_(groups), group_(place), local_(local)
                {
                }

                nd_range<Dimensions> extent_;
                range<Dimensions> groups_;
                id<Dimensions> group_;
                id<Dimensions> local_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
