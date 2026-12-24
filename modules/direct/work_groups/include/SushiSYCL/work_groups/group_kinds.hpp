/**************************************************************************/
/* group_kinds.hpp                                                        */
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
 * @file group_kinds.hpp
 * @brief Declares the two groups a work-item belongs to.
 * @author Mustafa Garip
 * @see modules/direct/work_groups/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL
{
    /// @brief Names the work-group of the calling work-item.
    struct WorkGroup
    {
            static constexpr GroupScope K_SCOPE = GroupScope::WorkGroup;
            static constexpr MemoryScope K_MEMORY_SCOPE = MemoryScope::WorkGroup;
    };

    /// @brief Names the sub-group of the calling work-item: neighbours in the last dimension that run
    /// close together.
    struct SubGroup
    {
            static constexpr GroupScope K_SCOPE = GroupScope::SubGroup;
            static constexpr MemoryScope K_MEMORY_SCOPE = MemoryScope::SubGroup;

            /// @brief Returns the number of the sub-group in its work-group.
            [[nodiscard]] static std::uint32_t id()
            {
                return CurrentTarget::sub_group_id();
            }

            /// @brief Returns how many sub-groups the work-group has.
            [[nodiscard]] static std::uint32_t count()
            {
                return CurrentTarget::sub_group_count();
            }

            /// @brief Returns the number of the work-item in the sub-group.
            [[nodiscard]] static std::uint32_t local_id()
            {
                return CurrentTarget::sub_group_local_id();
            }

            /// @brief Returns how many work-items the sub-group holds.
            [[nodiscard]] static std::uint32_t size()
            {
                return CurrentTarget::sub_group_size();
            }

            /// @brief Returns how many work-items a full sub-group holds.
            [[nodiscard]] static std::uint32_t max_size()
            {
                return CurrentTarget::sub_group_max_size();
            }
    };

    /// @brief Is true for the types that name a group.
    template <typename Candidate>
    inline constexpr bool names_group_v =
        std::is_same_v<Candidate, WorkGroup> || std::is_same_v<Candidate, SubGroup>;
} // namespace SushiSYCL
