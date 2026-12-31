/**************************************************************************/
/* nvptx_target.hpp                                                       */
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
 * @file nvptx_target.hpp
 * @brief Declares what an NVIDIA GPU supplies to the code of a kernel.
 * @author Mustafa Garip
 * @see modules/device/target_nvptx/README.md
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
#include <SushiSYCL/shuffle_groups/shuffle_groups.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>
#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_nvptx/nvptx_kernel_object.hpp>
#include <SushiSYCL/target_nvptx/nvptx_math.hpp>
#include <SushiSYCL/target_nvptx/nvptx_matrix.hpp>
#include <SushiSYCL/target_nvptx/nvptx_sizes.hpp>

namespace SushiSYCL::TargetNvptx
{
    /// @brief Serves the threads of a CUDA block; a sub-group is a warp.
    struct NvptxTarget : GpuBuiltins::FrontEndMemory,
                         GpuBuiltins::NativeHalf,
                         GpuBuiltins::SpacedAtomics<GpuBuiltins::ScopedOperations>,
                         GpuBuiltins::TrapRefusal,
                         NvptxMath,
                         NvptxMatrix,
                         NvptxSizes,
                         ShuffleGroups<NvptxTarget>
    {
            /// @brief Counts the work-items of a full sub-group.
            static constexpr std::uint32_t K_SUB_GROUP_SIZE = 32;

            /// @brief Counts the sub-groups of the largest work-group, 1,024 threads.
            static constexpr std::uint32_t K_MAX_SUB_GROUPS = 32;

            /// @brief Counts the work-items of a group that serves a plain range.
            static constexpr std::uint32_t K_RANGE_GROUP_SIZE = K_GPU_RANGE_GROUP_SIZE;

            /// @brief Counts the bytes of the largest kernel object, which PTX 8.0 sets.
            static constexpr std::size_t K_MAX_KERNEL_PARAM_BYTES = K_NVPTX_KERNEL_OBJECT_BYTES;

            /// @brief Is the compute capability of this pass; the driver writes 8.6 as 860.
            static constexpr std::uint64_t K_ARCHITECTURE = architecture_number(
                ArchitectureFamily::Nvidia, __SYCL_CUDA_ARCH__ / 100, __SYCL_CUDA_ARCH__ / 10 % 10);

            /// @brief Returns the place of the work-item in the launch.
            [[nodiscard]] static WorkItemPlace place() noexcept
            {
                return {{count(__nvvm_read_ptx_sreg_ctaid_z()),
                         count(__nvvm_read_ptx_sreg_ctaid_y()),
                         count(__nvvm_read_ptx_sreg_ctaid_x())},
                        {count(__nvvm_read_ptx_sreg_tid_z()), count(__nvvm_read_ptx_sreg_tid_y()),
                         count(__nvvm_read_ptx_sreg_tid_x())}};
            }

            /// @brief Returns the number of the work-item in a launch of one dimension.
            [[nodiscard]] static std::uint64_t range_item() noexcept
            {
                return std::uint64_t{count(__nvvm_read_ptx_sreg_ctaid_x())} *
                           count(__nvvm_read_ptx_sreg_ntid_x()) +
                       count(__nvvm_read_ptx_sreg_tid_x());
            }

            /// @brief Returns the number of the work-item in its work-group.
            [[nodiscard]] static std::uint32_t local_linear_id() noexcept
            {
                const std::uint32_t rows = count(__nvvm_read_ptx_sreg_ntid_y());
                const std::uint32_t columns = count(__nvvm_read_ptx_sreg_ntid_x());
                const std::uint32_t row = count(__nvvm_read_ptx_sreg_tid_z()) * rows +
                                          count(__nvvm_read_ptx_sreg_tid_y());
                return row * columns + count(__nvvm_read_ptx_sreg_tid_x());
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
                return count(__nvvm_read_ptx_sreg_laneid());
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
                // The barrier itself orders the accesses for the group that waits.
                const bool is_wider =
                    visibility > (scope == GroupScope::WorkGroup ? MemoryScope::WorkGroup
                                                                 : MemoryScope::SubGroup);
                if (is_wider)
                {
                    fence(MemoryOrder::AcquireRelease, visibility);
                }
                if (scope == GroupScope::WorkGroup)
                {
                    __nvvm_bar_sync(0);
                }
                else
                {
                    __nvvm_bar_warp_sync(K_EVERY_LANE);
                }
                if (is_wider)
                {
                    fence(MemoryOrder::AcquireRelease, visibility);
                }
            }

            /// @brief Returns the word the lane @p lane of the sub-group passes.
            [[nodiscard]] static std::uint32_t shuffle(std::uint32_t word, std::uint32_t lane)
            {
                return static_cast<std::uint32_t>(
                    __nvvm_shfl_sync_idx_i32(K_EVERY_LANE, static_cast<int>(word),
                                             static_cast<int>(lane),
                                             static_cast<int>(K_SUB_GROUP_SIZE - 1)));
            }

            /// @brief Returns whether @p value is true for a lane of the sub-group.
            [[nodiscard]] static bool any_lane(bool value)
            {
                return __nvvm_vote_any_sync(K_EVERY_LANE, value);
            }

            /// @brief Returns whether @p value is true for a work-item of @p scope; the barrier of a
            /// block combines the answers itself.
            [[nodiscard]] static bool any(GroupScope scope, bool value)
            {
                return scope == GroupScope::SubGroup ? any_lane(value) : __nvvm_bar0_or(value) != 0;
            }

        private:
            /// @brief Names every lane of a warp; an instruction waits for none that has no thread.
            static constexpr std::uint32_t K_EVERY_LANE = ~std::uint32_t{0};

            /// @brief Returns the count a special register holds.
            [[nodiscard]] static std::uint32_t count(int value) noexcept
            {
                return static_cast<std::uint32_t>(value);
            }

            /// @brief Returns how many work-items the work-group holds.
            [[nodiscard]] static std::uint32_t local_size() noexcept
            {
                return count(__nvvm_read_ptx_sreg_ntid_x()) * count(__nvvm_read_ptx_sreg_ntid_y()) *
                       count(__nvvm_read_ptx_sreg_ntid_z());
            }
    };
} // namespace SushiSYCL::TargetNvptx
