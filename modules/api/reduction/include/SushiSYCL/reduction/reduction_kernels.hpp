/**************************************************************************/
/* reduction_kernels.hpp                                                  */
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
 * @file reduction_kernels.hpp
 * @brief Declares the kernels that run a kernel of the program with its reducers.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/group_needs.hpp>
#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/commands/scratch_request.hpp>
#include <SushiSYCL/commands/user_kernel.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/item.hpp>
#include <SushiSYCL/index_space/nd_item.hpp>
#include <SushiSYCL/index_space/range.hpp>
#include <SushiSYCL/reduction/group_total.hpp>
#include <SushiSYCL/reduction/range_slice.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL::Api
{
    /// @brief Runs a kernel of the program for each place of a range, some in each work-item.
    template <int Dimensions, typename Kernel, typename Terms>
    class RangeReduction final
    {
        public:
            /// @brief Runs @p kernel over @p extent and reduces to @p total.
            RangeReduction(const sycl::range<Dimensions>& extent, const Kernel& kernel,
                           const GroupTotal<Terms>& total)
                : extent_(extent), kernel_(kernel), total_(total)
            {
            }

            /// @brief Lets the groups meet in @p memory.
            void take_scratch(const ScratchMemory& memory) noexcept
            {
                total_.take_scratch(memory);
            }

            /// @brief Visits the part of the work-item at @p place.
            void operator()(const WorkItemPlace& place) const
            {
                constexpr std::uint64_t K_GROUP_SIZE = CurrentTarget::K_RANGE_GROUP_SIZE;
                const std::uint64_t group = place.group[2];
                const std::uint64_t item = place.local[2];
                const RangeSlice<Dimensions, K_GROUP_SIZE> slice(extent_, total_.groups(), group,
                                                                 item);
                typename Terms::Partial partial = total_.terms().start();
                total_.terms().with_reducers(
                    partial,
                    [this, &slice](auto&... reducers)
                    {
                        slice.visit(
                            [this, &reducers...](const sycl::id<Dimensions>& index)
                            {
                                kernel_(sycl::item<Dimensions, false>(extent_, index), reducers...);
                            });
                    });
                if constexpr (K_GROUP_SIZE == 1)
                {
                    total_.add_group(group, partial);
                }
                else
                {
                    total_.add_item(group, item == 0, partial);
                }
            }

        private:
            sycl::range<Dimensions> extent_;
            Kernel kernel_;
            GroupTotal<Terms> total_;
    };

    /// @brief Runs a kernel of the program in each work-item of an `nd_range`.
    template <int Dimensions, typename Kernel, typename Terms>
    class NdRangeReduction final
    {
        public:
            /// @brief Runs @p kernel and reduces to @p total.
            /// @param is_empty Whether the program's range has no work-item to run the kernel in.
            NdRangeReduction(bool is_empty, const Kernel& kernel, const GroupTotal<Terms>& total)
                : is_empty_(is_empty), kernel_(kernel), total_(total)
            {
            }

            /// @brief Lets the groups meet in @p memory.
            void take_scratch(const ScratchMemory& memory) noexcept
            {
                total_.take_scratch(memory);
            }

            /// @brief Runs the kernel for @p item.
            void operator()(const sycl::nd_item<Dimensions>& item) const
            {
                typename Terms::Partial partial = total_.terms().start();
                if (!is_empty_)
                {
                    total_.terms().with_reducers(partial,
                                                 [this, &item](auto&... reducers)
                                                 {
                                                     kernel_(item, reducers...);
                                                 });
                }
                total_.add_item(item.get_group_linear_id(), item.get_local_linear_id() == 0,
                                partial);
            }

        private:
            bool is_empty_;
            Kernel kernel_;
            GroupTotal<Terms> total_;
    };
} // namespace SushiSYCL::Api

namespace SushiSYCL
{
    /// @brief Hands on which devices the kernel over a range takes; it sees no work-groups.
    template <int Dimensions, typename Kernel, typename Terms>
    struct KernelNeeds<Api::RangeReduction<Dimensions, Kernel, Terms>>
    {
            static constexpr GroupNeeds K_GROUPS{}; /**< Leaves the groups to the reduction. */
            static constexpr DeviceNeeds K_DEVICE =
                KernelNeeds<Kernel>::K_DEVICE; /**< Says which devices the kernel takes. */
    };

    /// @brief Hands on everything the kernel of an `nd_range` asks for.
    template <int Dimensions, typename Kernel, typename Terms>
    struct KernelNeeds<Api::NdRangeReduction<Dimensions, Kernel, Terms>> : KernelNeeds<Kernel>
    {
    };

    /// @brief Names the kernel the reductions over a range are part of.
    template <int Dimensions, typename Kernel, typename Terms>
    struct UserKernel<Api::RangeReduction<Dimensions, Kernel, Terms>> : UserKernel<Kernel>
    {
    };

    /// @brief Names the kernel the reductions of an `nd_range` are part of.
    template <int Dimensions, typename Kernel, typename Terms>
    struct UserKernel<Api::NdRangeReduction<Dimensions, Kernel, Terms>> : UserKernel<Kernel>
    {
    };
} // namespace SushiSYCL
