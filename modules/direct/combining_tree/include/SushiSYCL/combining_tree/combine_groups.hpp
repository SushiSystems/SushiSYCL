/**************************************************************************/
/* combine_groups.hpp                                                     */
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
 * @file combine_groups.hpp
 * @brief Declares how the work-groups of a kernel combine one value each.
 * @author Mustafa Garip
 * @see modules/direct/combining_tree/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/may_copy_bytes.hpp>
#include <SushiSYCL/commands/scratch_request.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/atomic_access.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/memory_space.hpp>

namespace SushiSYCL
{
    /// @brief Counts the values that meet at one node of the tree.
    inline constexpr std::uint64_t K_COMBINING_FAN_IN = 32;

    /// @brief Returns how many nodes @p values meet at.
    [[nodiscard]] constexpr std::uint64_t combining_nodes(std::uint64_t values) noexcept
    {
        return values / K_COMBINING_FAN_IN + (values % K_COMBINING_FAN_IN != 0 ? 1 : 0);
    }

    /// @brief Returns the memory `combine_groups` needs for a @p Value of each of @p groups.
    template <typename Value>
    [[nodiscard]] constexpr ScratchSize combining_scratch(std::uint64_t groups) noexcept
    {
        ScratchSize size;
        while (groups > 1)
        {
            size.bytes += groups * sizeof(Value);
            groups = combining_nodes(groups);
            size.counters += groups;
        }
        return size;
    }

    /**
     * @brief Combines the values of all groups in the order of the groups.
     *
     * One work-item of every group calls it. The last one to reach a node goes on with the values
     * of the node, so nobody waits, and the last of all calls @p finish with the total.
     * @param memory Holds what `combining_scratch<Value>(groups)` counts.
     */
    template <typename Value, typename Combine, typename Finish>
    void combine_groups(const ScratchMemory& memory, std::uint64_t groups, std::uint64_t group,
                        const Value& value, const Combine& combine, const Finish& finish)
    {
        static_assert(may_copy_bytes_v<Value>,
                      "Work-groups exchange values whose bytes can be copied.");
        static_assert(alignof(Value) <= ScratchMemory::K_ALIGNMENT,
                      "The scratch memory of a queue is aligned to 64 bytes.");
        constexpr AtomicAccess K_MEET{MemoryOrder::AcquireRelease, MemoryScope::Device,
                                      MemorySpace::Global};
        constexpr AtomicAccess K_RESET{MemoryOrder::Relaxed, MemoryScope::Device,
                                       MemorySpace::Global};
        Value total = value;
        auto* values = static_cast<Value*>(memory.bytes);
        std::uint32_t* counters = memory.counters;
        while (groups > 1)
        {
            __builtin_memcpy(static_cast<void*>(values + group), &total, sizeof(Value));
            const std::uint64_t node = group / K_COMBINING_FAN_IN;
            const std::uint64_t first = node * K_COMBINING_FAN_IN;
            const std::uint64_t left = groups - first;
            const std::uint64_t count = left < K_COMBINING_FAN_IN ? left : K_COMBINING_FAN_IN;
            if (CurrentTarget::atomic_add(counters + node, std::uint32_t{1}, K_MEET) + 1 != count)
            {
                return;
            }
            // Everyone has counted, so the next kernel finds a 0 again.
            CurrentTarget::atomic_store(counters + node, std::uint32_t{0}, K_RESET);
            total = values[first];
            for (std::uint64_t next = 1; next < count; ++next)
            {
                total = combine(total, values[first + next]);
            }
            values += groups;
            groups = combining_nodes(groups);
            counters += groups;
            group = node;
        }
        finish(total);
    }
} // namespace SushiSYCL
