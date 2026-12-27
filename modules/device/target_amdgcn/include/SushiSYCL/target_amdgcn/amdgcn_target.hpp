/**************************************************************************/
/* amdgcn_target.hpp                                                      */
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
 * @file amdgcn_target.hpp
 * @brief Declares what an AMD GPU supplies to the code of a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_amdgcn/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/gpu_builtins/front_end_memory.hpp>
#include <SushiSYCL/gpu_builtins/memory_comparison.hpp>
#include <SushiSYCL/gpu_builtins/native_half.hpp>
#include <SushiSYCL/gpu_builtins/scoped_operations.hpp>
#include <SushiSYCL/gpu_builtins/spaced_atomics.hpp>
#include <SushiSYCL/gpu_builtins/trap_refusal.hpp>
#include <SushiSYCL/gpu_builtins/unused_sizes.hpp>
#include <SushiSYCL/shuffle_groups/shuffle_groups.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_architecture.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_kernel_object.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_math.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL::TargetAmdgcn
{
    /// @brief Serves the work-items of a wavefront; a sub-group is a wave of 32 lanes.
    struct AmdgcnTarget : GpuBuiltins::FrontEndMemory,
                          GpuBuiltins::NativeHalf,
                          GpuBuiltins::SpacedAtomics<GpuBuiltins::ScopedOperations>,
                          GpuBuiltins::TrapRefusal,
                          GpuBuiltins::UnusedSizes,
                          AmdgcnMath,
                          ShuffleGroups<AmdgcnTarget>
    {
            /// @brief Counts the work-items of a full sub-group.
            static constexpr std::uint32_t K_SUB_GROUP_SIZE = 32;

            /// @brief Counts the sub-groups of the largest work-group, 1,024 work-items.
            static constexpr std::uint32_t K_MAX_SUB_GROUPS = 32;

            /// @brief Counts the work-items of a group that serves a plain range.
            static constexpr std::uint32_t K_RANGE_GROUP_SIZE = K_GPU_RANGE_GROUP_SIZE;

            /// @brief Counts the bytes of the largest kernel object HIP passes.
            static constexpr std::size_t K_MAX_KERNEL_PARAM_BYTES = K_AMDGCN_KERNEL_OBJECT_BYTES;

            /// @brief Is the `gfx` version of this pass.
            static constexpr std::uint64_t K_ARCHITECTURE =
                amdgcn_architecture(__amdgcn_processor__);

            /// @brief Returns the place of the work-item in the launch.
            [[nodiscard]] static WorkItemPlace place() noexcept
            {
                return {{count(__builtin_amdgcn_workgroup_id_z()),
                         count(__builtin_amdgcn_workgroup_id_y()),
                         count(__builtin_amdgcn_workgroup_id_x())},
                        {count(__builtin_amdgcn_workitem_id_z()),
                         count(__builtin_amdgcn_workitem_id_y()),
                         count(__builtin_amdgcn_workitem_id_x())}};
            }

            /// @brief Returns the number of the work-item in a launch of one dimension.
            [[nodiscard]] static std::uint64_t range_item() noexcept
            {
                return std::uint64_t{count(__builtin_amdgcn_workgroup_id_x())} *
                           count(__builtin_amdgcn_workgroup_size_x()) +
                       count(__builtin_amdgcn_workitem_id_x());
            }

            /// @brief Returns the number of the work-item in its work-group.
            [[nodiscard]] static std::uint32_t local_linear_id() noexcept
            {
                const std::uint32_t rows = count(__builtin_amdgcn_workgroup_size_y());
                const std::uint32_t columns = count(__builtin_amdgcn_workgroup_size_x());
                const std::uint32_t row = count(__builtin_amdgcn_workitem_id_z()) * rows +
                                          count(__builtin_amdgcn_workitem_id_y());
                return row * columns + count(__builtin_amdgcn_workitem_id_x());
            }

            /// @brief Returns the number of the sub-group in its work-group.
            [[nodiscard]] static std::uint32_t sub_group_id() noexcept
            {
                return local_linear_id() / K_SUB_GROUP_SIZE;
            }

            /// @brief Returns how many sub-groups the work-group has.
            [[nodiscard]] static std::uint32_t sub_group_count() noexcept
            {
                return (local_size() + K_SUB_GROUP_SIZE - 1) / K_SUB_GROUP_SIZE;
            }

            /// @brief Returns the number of the work-item in its sub-group.
            [[nodiscard]] static std::uint32_t sub_group_local_id() noexcept
            {
                return __builtin_amdgcn_mbcnt_lo(~0U, 0U);
            }

            /// @brief Returns how many work-items the sub-group holds.
            [[nodiscard]] static std::uint32_t sub_group_size() noexcept
            {
                const std::uint32_t left = local_size() - sub_group_id() * K_SUB_GROUP_SIZE;
                return left < K_SUB_GROUP_SIZE ? left : K_SUB_GROUP_SIZE;
            }

            /// @brief Returns how many work-items a full sub-group holds.
            [[nodiscard]] static constexpr std::uint32_t sub_group_max_size() noexcept
            {
                return K_SUB_GROUP_SIZE;
            }

            /// @brief Waits until all of @p scope are here; @p visibility sees what they wrote.
            static void barrier(GroupScope scope, MemoryScope visibility)
            {
                // The barrier instructions order no access, so the fences always stand around them.
                const MemoryScope least =
                    scope == GroupScope::WorkGroup ? MemoryScope::WorkGroup : MemoryScope::SubGroup;
                const MemoryScope seen_by = visibility > least ? visibility : least;
                fence(MemoryOrder::Release, seen_by);
                if (scope == GroupScope::WorkGroup)
                {
                    __builtin_amdgcn_s_barrier();
                }
                else
                {
                    __builtin_amdgcn_wave_barrier();
                }
                fence(MemoryOrder::Acquire, seen_by);
            }

            /// @brief Returns the word the lane @p lane of the sub-group passes.
            [[nodiscard]] static std::uint32_t shuffle(std::uint32_t word, std::uint32_t lane)
            {
                return __builtin_amdgcn_ds_bpermute(lane * sizeof(std::uint32_t), word);
            }

            /// @brief Returns whether @p value is true for a lane of the sub-group.
            [[nodiscard]] static bool any_lane(bool value)
            {
                return __builtin_amdgcn_ballot_w32(value) != 0;
            }

        private:
            /// @brief Returns the count a register holds.
            [[nodiscard]] static constexpr std::uint32_t count(std::uint32_t value) noexcept
            {
                return value;
            }

            /// @brief Returns how many work-items the work-group holds.
            [[nodiscard]] static std::uint32_t local_size() noexcept
            {
                return count(__builtin_amdgcn_workgroup_size_x()) *
                       count(__builtin_amdgcn_workgroup_size_y()) *
                       count(__builtin_amdgcn_workgroup_size_z());
            }
    };
} // namespace SushiSYCL::TargetAmdgcn
