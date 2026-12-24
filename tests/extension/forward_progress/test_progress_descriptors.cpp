/**************************************************************************/
/* test_progress_descriptors.cpp                                          */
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
 * @file test_progress_descriptors.cpp
 * @brief Checks which promises about progress a device lists.
 * @author Mustafa Garip
 * @see tests/extension/forward_progress/README.md
 */

#include <SushiSYCL/forward_progress/progress_descriptors.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/devices/device_selector.hpp>
#include <SushiSYCL/group_progress/progress_guarantee.hpp>
#include <SushiSYCL/group_progress/progress_queries.hpp>

namespace experimental = sycl::ext::oneapi::experimental;
namespace questions = experimental::info::device;
using experimental::execution_scope;
using experimental::forward_progress_guarantee;
using SushiSYCL::Extension::K_PROGRESS_QUERIES;
using SushiSYCL::Extension::strength_of;
using SushiSYCL::Runtime::ProgressGuarantee;

static_assert(K_PROGRESS_QUERIES[0] == SushiSYCL::Runtime::K_WORK_ITEM_PROGRESS.name());
static_assert(K_PROGRESS_QUERIES[1] == SushiSYCL::Runtime::K_SUB_GROUP_PROGRESS.name());
static_assert(K_PROGRESS_QUERIES[2] == SushiSYCL::Runtime::K_WORK_GROUP_PROGRESS.name());
static_assert(strength_of(forward_progress_guarantee::parallel) ==
              static_cast<int>(ProgressGuarantee::Parallel));
static_assert(strength_of(forward_progress_guarantee::concurrent) ==
              static_cast<int>(ProgressGuarantee::Concurrent));

namespace
{
    using Guarantees = std::vector<forward_progress_guarantee>;
} // namespace

TEST(Small_ProgressDescriptors, ListWhatTheHostPromisesForItsGroupsStrongestFirst)
{
    const sycl::device host{sycl::cpu_selector_v};
    using Question = questions::work_group_progress_capabilities<execution_scope::root_group>;
    EXPECT_EQ(host.get_info<Question>(), (Guarantees{forward_progress_guarantee::parallel,
                                                     forward_progress_guarantee::weakly_parallel}));
}

TEST(Small_ProgressDescriptors, ListNoMoreForAWorkItemThanForWhatHoldsIt)
{
    const sycl::device host{sycl::cpu_selector_v};
    const Guarantees weakest{forward_progress_guarantee::weakly_parallel};
    EXPECT_EQ(
        host.get_info<questions::sub_group_progress_capabilities<execution_scope::work_group>>(),
        weakest);
    EXPECT_EQ(
        host.get_info<questions::work_item_progress_capabilities<execution_scope::sub_group>>(),
        weakest);
    EXPECT_EQ(
        host.get_info<questions::work_item_progress_capabilities<execution_scope::root_group>>(),
        weakest);
}
