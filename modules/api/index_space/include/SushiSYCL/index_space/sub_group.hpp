/**************************************************************************/
/* sub_group.hpp                                                          */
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
 * @file sub_group.hpp
 * @brief Declares the sub-group of a work-item.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <int Dimensions>
        class nd_item;

        class sub_group;

        namespace ext::oneapi::this_work_item
        {
            [[nodiscard]] constexpr sub_group get_sub_group() noexcept;
        } // namespace ext::oneapi::this_work_item

        /// @brief Is the sub-group of the calling work-item, which `nd_item::get_sub_group` returns.
        class sub_group
        {
            public:
                using id_type = id<1>;
                using range_type = range<1>;
                using linear_id_type = std::uint32_t;
                static constexpr int dimensions = 1;
                static constexpr memory_scope fence_scope = memory_scope::sub_group;

                /// @brief Returns the place of the sub-group in its work-group.
                [[nodiscard]] id<1> get_group_id() const noexcept
                {
                    return get_group_linear_id();
                }

                /// @brief Returns the number of the sub-group in its work-group.
                [[nodiscard]] std::uint32_t get_group_linear_id() const noexcept
                {
                    return SushiSYCL::SubGroup::id();
                }

                /// @brief Returns the place of the calling work-item in the sub-group.
                [[nodiscard]] id<1> get_local_id() const noexcept
                {
                    return get_local_linear_id();
                }

                /// @brief Returns the number of the calling work-item in the sub-group.
                [[nodiscard]] std::uint32_t get_local_linear_id() const noexcept
                {
                    return SushiSYCL::SubGroup::local_id();
                }

                /// @brief Returns the number of sub-groups of the work-group.
                [[nodiscard]] range<1> get_group_range() const noexcept
                {
                    return get_group_linear_range();
                }

                /// @brief Returns the number of sub-groups of the work-group as one number.
                [[nodiscard]] std::uint32_t get_group_linear_range() const noexcept
                {
                    return SushiSYCL::SubGroup::count();
                }

                /// @brief Returns the number of work-items of the sub-group.
                [[nodiscard]] range<1> get_local_range() const noexcept
                {
                    return get_local_linear_range();
                }

                /// @brief Returns the number of work-items of the sub-group as one number.
                [[nodiscard]] std::uint32_t get_local_linear_range() const noexcept
                {
                    return SushiSYCL::SubGroup::size();
                }

                /// @brief Returns the number of work-items of a full sub-group.
                [[nodiscard]] range<1> get_max_local_range() const noexcept
                {
                    return SushiSYCL::SubGroup::max_size();
                }

                /// @brief Returns whether the calling work-item is the first of the sub-group.
                [[nodiscard]] bool leader() const noexcept
                {
                    return get_local_linear_id() == 0;
                }

                /// @brief Is true, since a work-item is in one sub-group alone.
                friend constexpr bool operator==(const sub_group&, const sub_group&) noexcept
                {
                    return true;
                }

                /// @brief Is false, since a work-item is in one sub-group alone.
                friend constexpr bool operator!=(const sub_group&, const sub_group&) noexcept
                {
                    return false;
                }

            private:
                template <int Dimensions>
                friend class nd_item;

                friend constexpr sub_group
                ext::oneapi::this_work_item::get_sub_group() noexcept;

                constexpr sub_group() noexcept = default;
        };

        namespace ext::oneapi::this_work_item
        {
            /// @brief Returns the sub-group of the calling work-item to a function without its item.
            [[nodiscard]] constexpr sub_group get_sub_group() noexcept
            {
                return {};
            }
        } // namespace ext::oneapi::this_work_item
    } // namespace sushisycl_v0
} // namespace sycl
