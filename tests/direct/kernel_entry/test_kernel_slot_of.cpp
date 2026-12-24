/**************************************************************************/
/* test_kernel_slot_of.cpp                                                */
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
 * @file test_kernel_slot_of.cpp
 * @brief Tests what the slot of a kernel says about it.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/kernel_slot_of.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/group_context.hpp>

#include "language_mode.hpp"

/// @brief Names a kernel.
class SlotKernel;

/// @brief Names a kernel with work-groups.
class GroupSlotKernel;

namespace
{
    /// @brief Counts the items it runs for.
    struct CountItems
    {
            static constexpr bool K_HAS_WORK_GROUPS = false;

            void operator()(std::uint64_t, std::uint64_t, std::uint64_t) const
            {
                ++*count;
            }

            int* count;
    };

    /// @brief Counts the work-items it runs for.
    struct CountGroupItems
    {
            static constexpr bool K_HAS_WORK_GROUPS = true;

            void operator()(const SushiSYCL::WorkItemPlace&) const
            {
                ++*count;
            }

            int* count;
    };
} // namespace

TEST(Small_KernelSlotOf, SY_IN_MODE(HoldsTheSymbolOfTheKernelsName))
{
    EXPECT_STREQ((SushiSYCL::kernel_slot_of<SlotKernel, CountItems>.name), "_ZTS10SlotKernel");
}

TEST(Small_KernelSlotOf, SY_IN_MODE(HoldsTheHostsCodeOfTheKernel))
{
    int count = 0;
    const CountItems kernel{&count};
    const auto& slot = SushiSYCL::kernel_slot_of<SlotKernel, CountItems>;
    ASSERT_NE(slot.host_kernel, nullptr);
    slot.host_kernel->run_range(&kernel, {{1, 2, 3}, 0, 6});
    EXPECT_EQ(count, 6);
}

TEST(Small_KernelSlotOf, SY_IN_MODE(HoldsTheHostsCodeOfAKernelWithWorkGroups))
{
    int count = 0;
    const CountGroupItems kernel{&count};
    const auto& slot = SushiSYCL::kernel_slot_of<GroupSlotKernel, CountGroupItems>;
    ASSERT_NE(slot.host_kernel, nullptr);
    ASSERT_EQ(slot.host_kernel->run_range, nullptr);
    SushiSYCL::TargetHost::GroupContext context;
    context.local_range[0] = 1;
    context.local_range[1] = 2;
    context.local_range[2] = 3;
    context.item_count = 6;
    slot.host_kernel->run_group(&kernel, context);
    EXPECT_EQ(count, 6);
}

TEST(Small_KernelSlotOf, SY_IN_MODE(NamesTheSourceItIsIn))
{
    EXPECT_EQ((SushiSYCL::kernel_slot_of<SlotKernel, CountItems>.source),
              &SushiSYCL::K_SOURCE_ANCHOR);
}
