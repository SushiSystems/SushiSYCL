/**************************************************************************/
/* test_reduction_kernels.cpp                                             */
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
 * @file test_reduction_kernels.cpp
 * @brief Tests a kernel with reducers in the work-items of one group.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/reduction_kernels.hpp>

#include <gtest/gtest.h>

#include <type_traits>

#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/term_pack.hpp>

#include "api/nd_group.hpp"

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns 100 plus the numbers from 0 to 39, added by the work-items of one group.
    int sum_of_one_group(bool is_empty)
    {
        int variable = 100;
        const auto sums = sycl::reduction(&variable, sycl::plus<>());
        using Terms = TermPack<std::remove_const_t<decltype(sums)>>;
        const auto kernel = [](sycl::nd_item<1> item, auto& sum)
        {
            sum += static_cast<int>(item.get_local_id(0));
        };
        const NdRangeReduction<1, std::remove_const_t<decltype(kernel)>, Terms> reduction(
            is_empty, kernel, GroupTotal<Terms>(Terms(sums), 1));
        static_cast<void>(results_of_items(40,
                                           [&reduction](sycl::nd_item<1> item)
                                           {
                                               reduction(item);
                                               return 0;
                                           }));
        return variable;
    }
} // namespace

TEST(Small_NdRangeReduction, CombinesWhatTheWorkItemsGive)
{
    EXPECT_EQ(sum_of_one_group(false), 880);
}

TEST(Small_NdRangeReduction, RunsNoKernelForAnEmptyRange)
{
    EXPECT_EQ(sum_of_one_group(true), 100);
}

namespace
{
    /// @brief Asks for groups of 8 and sub-groups of 32.
    struct FixedSizes
    {
    };
} // namespace

template <>
struct SushiSYCL::KernelNeeds<FixedSizes>
{
        static constexpr GroupNeeds K_GROUPS{1, {{1, 1, 8}}, {{0, 0, 0}}, 0};
        static constexpr DeviceNeeds K_DEVICE{32, nullptr, 0};
};

TEST(Small_ReductionKernels, HandOnWhatTheirKernelAsksFor)
{
    using RangeNeeds = SushiSYCL::KernelNeeds<RangeReduction<1, FixedSizes, TermPack<>>>;
    using GroupedNeeds = SushiSYCL::KernelNeeds<NdRangeReduction<1, FixedSizes, TermPack<>>>;
    EXPECT_FALSE(RangeNeeds::K_GROUPS.fixes_size());
    EXPECT_EQ(RangeNeeds::K_DEVICE.sub_group_size, 32U);
    EXPECT_TRUE(GroupedNeeds::K_GROUPS.fixes_size());
    EXPECT_EQ(GroupedNeeds::K_DEVICE.sub_group_size, 32U);
}

TEST(Small_ReductionKernels, AreKnownAsTheKernelTheProgramGave)
{
    using Ranged = SushiSYCL::UserKernel<RangeReduction<1, FixedSizes, TermPack<>>>;
    using Grouped = SushiSYCL::UserKernel<NdRangeReduction<1, FixedSizes, TermPack<>>>;
    EXPECT_TRUE((std::is_same_v<Ranged::Type, FixedSizes>));
    EXPECT_TRUE((std::is_same_v<Grouped::Type, FixedSizes>));
}
