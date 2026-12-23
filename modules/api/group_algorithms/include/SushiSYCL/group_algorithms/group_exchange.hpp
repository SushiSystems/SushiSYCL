/**************************************************************************/
/* group_exchange.hpp                                                     */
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
 * @file group_exchange.hpp
 * @brief Declares how the work-items of a group read values of each other.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/index_space/linear_index.hpp>
#include <SushiSYCL/work_groups/group_algorithms.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns the @p value of the work-item @p source of @p group; a work-item that asks for
    /// one behind the last gets its own.
    template <typename Group, typename Value>
    [[nodiscard]] Value value_of_neighbour(const Group& group, const Value& value,
                                           std::uint64_t source)
    {
        return select(GroupKindOf<Group>(), value,
                      source < group.get_local_linear_range() ? source
                                                              : group.get_local_linear_id());
    }
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns the @p value of the work-item with the linear id @p source of @p group.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T group_broadcast(Group /*group*/, T value,
                                        typename Group::linear_id_type source)
        {
            return SushiSYCL::select(SushiSYCL::Api::GroupKindOf<Group>(), value, source);
        }

        /// @brief Returns the @p value of the work-item at @p source of @p group.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T group_broadcast(Group group, T value, typename Group::id_type source)
        {
            return SushiSYCL::select(SushiSYCL::Api::GroupKindOf<Group>(), value,
                                     SushiSYCL::Api::linear_index(source, group.get_local_range()));
        }

        /// @brief Returns the @p value of the first work-item of @p group.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T group_broadcast(Group group, T value)
        {
            return group_broadcast(group, value, typename Group::linear_id_type{0});
        }

        /// @brief Returns the @p value of the work-item at @p source, which each chooses itself.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T select_from_group(Group group, T value, typename Group::id_type source)
        {
            return SushiSYCL::Api::value_of_neighbour(
                group, value, SushiSYCL::Api::linear_index(source, group.get_local_range()));
        }

        /// @brief Returns the @p value of the work-item @p distance places behind the calling one.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T shift_group_left(Group group, T value,
                                         typename Group::linear_id_type distance = 1)
        {
            return SushiSYCL::Api::value_of_neighbour(
                group, value, std::uint64_t{group.get_local_linear_id()} + distance);
        }

        /// @brief Returns the @p value of the work-item @p distance places before the calling one.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T shift_group_right(Group group, T value,
                                          typename Group::linear_id_type distance = 1)
        {
            // A distance past the first work-item wraps to a number behind the last one.
            return SushiSYCL::Api::value_of_neighbour(
                group, value, std::uint64_t{group.get_local_linear_id()} - distance);
        }

        /// @brief Returns the @p value of the work-item whose number differs in the bits of @p mask.
        template <typename Group, typename T, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] T permute_group_by_xor(Group group, T value,
                                             typename Group::linear_id_type mask)
        {
            return SushiSYCL::Api::value_of_neighbour(
                group, value, std::uint64_t{group.get_local_linear_id()} ^ mask);
        }
    } // namespace sushisycl_v0
} // namespace sycl
