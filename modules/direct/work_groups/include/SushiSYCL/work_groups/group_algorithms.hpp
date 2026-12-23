/**************************************************************************/
/* group_algorithms.hpp                                                   */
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
 * @file group_algorithms.hpp
 * @brief Declares what the work-items of a group compute together.
 * @author Mustafa Garip
 * @see modules/direct/work_groups/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL
{
    /// @brief Returns the @p value of the work-item @p source of the group.
    /// @tparam Value A type whose bytes can be copied, here and below.
    /// @pre Every work-item of the group calls this, and @p source is one of them, here and below.
    template <typename Group, typename Value, std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] Value select(Group, const Value& value, std::uint64_t source)
    {
        static_assert(std::is_trivially_copyable_v<Value>,
                      "Work-items exchange values whose bytes can be copied.");
        return CurrentTarget::select(Group::K_SCOPE, value, source);
    }

    /// @brief Returns the values of the group combined in the order of the work-items.
    template <typename Group, typename Value, typename Combine,
              std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] Value reduce(Group, const Value& value, Combine combine)
    {
        static_assert(std::is_trivially_copyable_v<Value>,
                      "Work-items exchange values whose bytes can be copied.");
        return CurrentTarget::reduce(Group::K_SCOPE, value, combine);
    }

    /// @brief Returns the values up to that of the calling work-item, combined in order.
    template <typename Group, typename Value, typename Combine,
              std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] Value inclusive_scan(Group, const Value& value, Combine combine)
    {
        static_assert(std::is_trivially_copyable_v<Value>,
                      "Work-items exchange values whose bytes can be copied.");
        return CurrentTarget::inclusive_scan(Group::K_SCOPE, value, combine);
    }

    /// @brief Returns @p first combined with the values before that of the calling work-item.
    /// @pre @p first is the same for every work-item.
    template <typename Group, typename Value, typename Combine,
              std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] Value exclusive_scan(Group, const Value& value, const Value& first,
                                       Combine combine)
    {
        static_assert(std::is_trivially_copyable_v<Value>,
                      "Work-items exchange values whose bytes can be copied.");
        return CurrentTarget::exclusive_scan(Group::K_SCOPE, value, first, combine);
    }

    /// @brief Returns whether @p value is true for a work-item of the group.
    template <typename Group, std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] bool any_of(Group group, bool value)
    {
        return reduce(group, value,
                      [](bool left, bool right)
                      {
                          return left || right;
                      });
    }

    /// @brief Returns whether @p value is true for every work-item of the group.
    template <typename Group, std::enable_if_t<names_group_v<Group>, int> = 0>
    [[nodiscard]] bool all_of(Group group, bool value)
    {
        return !any_of(group, !value);
    }
} // namespace SushiSYCL
