/**************************************************************************/
/* barrier.hpp                                                            */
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
 * @file barrier.hpp
 * @brief Declares the barrier of a group.
 * @author Mustafa Garip
 * @see modules/direct/work_groups/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL
{
    /// @brief Waits until every work-item of the group has called this.
    /// @param visibility Says who sees what the group wrote before.
    template <typename Group, std::enable_if_t<names_group_v<Group>, int> = 0>
    void barrier(Group, MemoryScope visibility = Group::K_MEMORY_SCOPE)
    {
        CurrentTarget::barrier(Group::K_SCOPE, visibility);
    }
} // namespace SushiSYCL
