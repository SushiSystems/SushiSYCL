/**************************************************************************/
/* test_gpu_traits.cpp                                                    */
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
 * @file test_gpu_traits.cpp
 * @brief Tests the answers that follow from what a driver tells about a GPU.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_traits.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::GpuBackend::gpu_facts;
using SushiSYCL::GpuBackend::GpuTraits;

namespace
{
    /// @brief Returns the answer of @p facts to @p query.
    template <typename Value>
    Value answer(const DeviceFacts& facts, DeviceQuery<Value> query)
    {
        return DeviceQuery<Value>::decode(facts.find(query.name()).value()).value();
    }
} // namespace

TEST(Small_GpuTraits, AnswersInSubGroupsOf32)
{
    GpuTraits traits;
    traits.group_items = 1024;
    traits.group_sizes = {64, 1024, 1024};
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_EQ(answer(facts, K_SUB_GROUP_SIZES), std::vector<std::uint64_t>{32});
    EXPECT_EQ(answer(facts, K_MAX_SUB_GROUPS), 32U);
    EXPECT_EQ(answer(facts, K_MAX_WORK_ITEM_SIZES), (std::vector<std::uint64_t>{64, 1024, 1024}));
}

TEST(Small_GpuTraits, CountsSubGroupsOfTheSmallestSize)
{
    GpuTraits traits;
    traits.group_items = 512;
    traits.sub_group_sizes = {32, 16};
    EXPECT_EQ(answer(gpu_facts(traits), K_MAX_SUB_GROUPS), 32U);
    traits.sub_group_sizes.clear();
    EXPECT_EQ(answer(gpu_facts(traits), K_MAX_SUB_GROUPS), 512U);
}

TEST(Small_GpuTraits, NeedsBothConcurrentAccessAndHostAtomicsToUpdateSharedMemoryAtOnce)
{
    GpuTraits traits;
    traits.has_shared_memory = true;
    traits.has_concurrent_shared_memory = true;
    EXPECT_FALSE(answer(gpu_facts(traits), K_ASPECT_USM_ATOMIC_SHARED));
    traits.has_host_atomics = true;
    EXPECT_TRUE(answer(gpu_facts(traits), K_ASPECT_USM_ATOMIC_SHARED));
    EXPECT_TRUE(answer(gpu_facts(traits), K_ASPECT_USM_ATOMIC_HOST));
}
