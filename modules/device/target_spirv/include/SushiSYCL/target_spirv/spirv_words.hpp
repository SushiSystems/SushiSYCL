/**************************************************************************/
/* spirv_words.hpp                                                        */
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
 * @file spirv_words.hpp
 * @brief Declares the numbers SPIR-V gives scopes and memory orders.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL::TargetSpirv
{
    /// @brief Returns SPIR-V's number of the memory scope @p scope.
    [[nodiscard]] constexpr int spirv_scope(MemoryScope scope) noexcept
    {
        switch (scope)
        {
            case MemoryScope::WorkItem: return 4;
            case MemoryScope::SubGroup: return 3;
            case MemoryScope::WorkGroup: return 2;
            case MemoryScope::Device: return 1;
            case MemoryScope::System: break;
        }
        return 0;
    }

    /// @brief Returns SPIR-V's number of the scope a barrier for @p scope waits for.
    [[nodiscard]] constexpr int spirv_scope(GroupScope scope) noexcept
    {
        return spirv_scope(scope == GroupScope::WorkGroup ? MemoryScope::WorkGroup
                                                          : MemoryScope::SubGroup);
    }

    /// @brief Returns SPIR-V's semantics of @p order for the memories that work-items share.
    [[nodiscard]] constexpr int spirv_semantics(MemoryOrder order) noexcept
    {
        constexpr int K_SUB_GROUP_MEMORY = 0x080;
        constexpr int K_WORK_GROUP_MEMORY = 0x100;
        constexpr int K_CROSS_WORK_GROUP_MEMORY = 0x200;
        constexpr int K_MEMORIES =
            K_SUB_GROUP_MEMORY | K_WORK_GROUP_MEMORY | K_CROSS_WORK_GROUP_MEMORY;
        switch (order)
        {
            case MemoryOrder::Relaxed: return 0;
            case MemoryOrder::Acquire: return 0x002 | K_MEMORIES;
            case MemoryOrder::Release: return 0x004 | K_MEMORIES;
            case MemoryOrder::AcquireRelease: return 0x008 | K_MEMORIES;
            case MemoryOrder::Sequential: break;
        }
        return 0x010 | K_MEMORIES;
    }
} // namespace SushiSYCL::TargetSpirv
