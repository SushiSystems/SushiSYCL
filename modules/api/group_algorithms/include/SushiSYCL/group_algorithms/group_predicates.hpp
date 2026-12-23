/**************************************************************************/
/* group_predicates.hpp                                                   */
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
 * @file group_predicates.hpp
 * @brief Declares the yes-or-no questions a group answers together.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/work_groups/group_algorithms.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns whether @p value is true for a work-item of @p group.
        template <typename Group, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool any_of_group(Group /*group*/, bool value)
        {
            return SushiSYCL::any_of(SushiSYCL::Api::GroupKindOf<Group>(), value);
        }

        /// @brief Returns whether @p test holds for the @p value of a work-item of @p group.
        template <typename Group, typename T, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool any_of_group(Group group, T value, Predicate test)
        {
            return any_of_group(group, static_cast<bool>(test(value)));
        }

        /// @brief Returns whether @p value is true for every work-item of @p group.
        template <typename Group, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool all_of_group(Group /*group*/, bool value)
        {
            return SushiSYCL::all_of(SushiSYCL::Api::GroupKindOf<Group>(), value);
        }

        /// @brief Returns whether @p test holds for the @p value of every work-item of @p group.
        template <typename Group, typename T, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool all_of_group(Group group, T value, Predicate test)
        {
            return all_of_group(group, static_cast<bool>(test(value)));
        }

        /// @brief Returns whether @p value is true for no work-item of @p group.
        template <typename Group, std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool none_of_group(Group group, bool value)
        {
            return !any_of_group(group, value);
        }

        /// @brief Returns whether @p test holds for the @p value of no work-item of @p group.
        template <typename Group, typename T, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool none_of_group(Group group, T value, Predicate test)
        {
            return none_of_group(group, static_cast<bool>(test(value)));
        }
    } // namespace sushisycl_v0
} // namespace sycl
