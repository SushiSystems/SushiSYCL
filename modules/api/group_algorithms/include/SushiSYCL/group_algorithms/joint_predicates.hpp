/**************************************************************************/
/* joint_predicates.hpp                                                   */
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
 * @file joint_predicates.hpp
 * @brief Declares the questions a group asks about an array.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/group_algorithms/group_predicates.hpp>
#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/group_algorithms/joint_slice.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Returns whether @p test holds for an element from @p first up to @p last.
        /// @pre Every work-item of @p group calls this with the same arrays, here and below.
        template <typename Group, typename Ptr, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool joint_any_of(Group group, Ptr first, Ptr last, Predicate test)
        {
            const SushiSYCL::Api::JointSlice slice =
                SushiSYCL::Api::joint_slice_of(group, static_cast<std::size_t>(last - first));
            bool is_found = false;
            for (std::size_t element = slice.begin; element < slice.end && !is_found; ++element)
            {
                is_found = static_cast<bool>(test(first[element]));
            }
            return any_of_group(group, is_found);
        }

        /// @brief Returns whether @p test holds for every element from @p first up to @p last.
        template <typename Group, typename Ptr, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool joint_all_of(Group group, Ptr first, Ptr last, Predicate test)
        {
            return !joint_any_of(group, first, last,
                                 [&test](const auto& element)
                                 {
                                     return !static_cast<bool>(test(element));
                                 });
        }

        /// @brief Returns whether @p test holds for no element from @p first up to @p last.
        template <typename Group, typename Ptr, typename Predicate,
                  std::enable_if_t<is_group_v<Group>, int> = 0>
        [[nodiscard]] bool joint_none_of(Group group, Ptr first, Ptr last, Predicate test)
        {
            return !joint_any_of(group, first, last, test);
        }
    } // namespace sushisycl_v0
} // namespace sycl
