/**************************************************************************/
/* test_host_target.cpp                                                   */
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
 * @file test_host_target.cpp
 * @brief Tests where a work-item of the host stands in its sub-group.
 * @author Mustafa Garip
 * @see tests/device/target_host/README.md
 */

#include <SushiSYCL/target_host/host_target.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/target_host/group_context.hpp>

using SushiSYCL::TargetHost::GroupContext;
using SushiSYCL::TargetHost::HostTarget;
using SushiSYCL::TargetHost::running_group;

namespace
{
    /// @brief Lets the test's thread run a work-item of a group of 70.
    class Small_HostSubGroup : public ::testing::Test
    {
        protected:
            void SetUp() override
            {
                context_.item_count = 70;
                running_group = &context_;
            }

            void TearDown() override
            {
                running_group = nullptr;
            }

            GroupContext context_;
    };
} // namespace

TEST_F(Small_HostSubGroup, CountsAFullSubGroup)
{
    context_.current = 45;
    EXPECT_EQ(HostTarget::sub_group_id(), 1U);
    EXPECT_EQ(HostTarget::sub_group_local_id(), 13U);
    EXPECT_EQ(HostTarget::sub_group_size(), 32U);
    EXPECT_EQ(HostTarget::sub_group_count(), 3U);
}

TEST_F(Small_HostSubGroup, CountsWhatIsLeftForTheLastSubGroup)
{
    context_.current = 69;
    EXPECT_EQ(HostTarget::sub_group_id(), 2U);
    EXPECT_EQ(HostTarget::sub_group_local_id(), 5U);
    EXPECT_EQ(HostTarget::sub_group_size(), 6U);
}
