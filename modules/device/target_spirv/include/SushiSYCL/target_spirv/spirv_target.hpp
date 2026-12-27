/**************************************************************************/
/* spirv_target.hpp                                                       */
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
 * @file spirv_target.hpp
 * @brief Declares what a GPU that takes SPIR-V supplies to the code of a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_spirv/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/gpu_builtins/front_end_memory.hpp>
#include <SushiSYCL/gpu_builtins/memory_comparison.hpp>
#include <SushiSYCL/gpu_builtins/native_half.hpp>
#include <SushiSYCL/gpu_builtins/spaced_atomics.hpp>
#include <SushiSYCL/gpu_builtins/trap_refusal.hpp>
#include <SushiSYCL/shuffle_groups/shuffle_groups.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_spirv/spirv_instructions.hpp>
#include <SushiSYCL/target_spirv/spirv_kernel_object.hpp>
#include <SushiSYCL/target_spirv/spirv_math.hpp>
#include <SushiSYCL/target_spirv/spirv_operations.hpp>
#include <SushiSYCL/target_spirv/spirv_sizes.hpp>
#include <SushiSYCL/target_spirv/spirv_variables.hpp>
#include <SushiSYCL/target_spirv/spirv_words.hpp>

namespace SushiSYCL::TargetSpirv
{
    /// @brief Serves work-items through SPIR-V's built-ins; the driver chooses the sub-group size.
    struct SpirvTarget : GpuBuiltins::FrontEndMemory,
                         GpuBuiltins::NativeHalf,
                         GpuBuiltins::SpacedAtomics<SpirvOperations>,
                         GpuBuiltins::TrapRefusal,
                         SpirvMath,
                         SpirvSizes,
                         ShuffleGroups<SpirvTarget>
    {
            /// @brief Counts the sub-groups of the largest work-group: 1,024 work-items by eights.
            static constexpr std::uint32_t K_MAX_SUB_GROUPS = 128;

            /// @brief Counts the work-items of a group that serves a plain range.
            static constexpr std::uint32_t K_RANGE_GROUP_SIZE = K_GPU_RANGE_GROUP_SIZE;

            /// @brief Counts the bytes of the largest kernel object Intel's GPUs take.
            static constexpr std::size_t K_MAX_KERNEL_PARAM_BYTES = K_SPIRV_KERNEL_OBJECT_BYTES;

            /// @brief Returns the place of the work-item in the launch.
            [[nodiscard]] static WorkItemPlace place() noexcept
            {
                return {{__spirv_BuiltInWorkgroupId(2), __spirv_BuiltInWorkgroupId(1),
                         __spirv_BuiltInWorkgroupId(0)},
                        {__spirv_BuiltInLocalInvocationId(2), __spirv_BuiltInLocalInvocationId(1),
                         __spirv_BuiltInLocalInvocationId(0)}};
            }

            /// @brief Returns the number of the work-item in a launch of one dimension.
            [[nodiscard]] static std::uint64_t range_item() noexcept
            {
                return __spirv_BuiltInGlobalInvocationId(0);
            }

            /// @brief Returns the number of the work-item in its work-group.
            [[nodiscard]] static std::uint32_t local_linear_id() noexcept
            {
                const std::uint64_t row =
                    __spirv_BuiltInLocalInvocationId(2) * __spirv_BuiltInWorkgroupSize(1) +
                    __spirv_BuiltInLocalInvocationId(1);
                return static_cast<std::uint32_t>(row * __spirv_BuiltInWorkgroupSize(0) +
                                                  __spirv_BuiltInLocalInvocationId(0));
            }

            /// @brief Returns the number of the sub-group in its work-group.
            [[nodiscard]] static std::uint32_t sub_group_id() noexcept
            {
                return __spirv_BuiltInSubgroupId();
            }

            /// @brief Returns how many sub-groups the work-group has.
            [[nodiscard]] static std::uint32_t sub_group_count() noexcept
            {
                return __spirv_BuiltInNumSubgroups();
            }

            /// @brief Returns the number of the work-item in its sub-group.
            [[nodiscard]] static std::uint32_t sub_group_local_id() noexcept
            {
                return __spirv_BuiltInSubgroupLocalInvocationId();
            }

            /// @brief Returns how many work-items the sub-group holds.
            [[nodiscard]] static std::uint32_t sub_group_size() noexcept
            {
                return __spirv_BuiltInSubgroupSize();
            }

            /// @brief Returns how many work-items a full sub-group holds.
            [[nodiscard]] static std::uint32_t sub_group_max_size() noexcept
            {
                return __spirv_BuiltInSubgroupMaxSize();
            }

            /// @brief Waits until all of @p scope are here; @p visibility sees what they wrote.
            static void barrier(GroupScope scope, MemoryScope visibility)
            {
                const MemoryScope least =
                    scope == GroupScope::WorkGroup ? MemoryScope::WorkGroup : MemoryScope::SubGroup;
                __spirv_ControlBarrier(spirv_scope(scope),
                                       spirv_scope(visibility > least ? visibility : least),
                                       spirv_semantics(MemoryOrder::Sequential));
            }

            /// @brief Returns the word the lane @p lane of the sub-group passes.
            [[nodiscard]] static std::uint32_t shuffle(std::uint32_t word, std::uint32_t lane)
            {
                return __spirv_GroupNonUniformShuffle(spirv_scope(GroupScope::SubGroup), word,
                                                      lane);
            }

            /// @brief Returns whether @p value is true for a lane of the sub-group.
            [[nodiscard]] static bool any_lane(bool value)
            {
                return __spirv_GroupNonUniformAny(spirv_scope(GroupScope::SubGroup), value);
            }
    };
} // namespace SushiSYCL::TargetSpirv
