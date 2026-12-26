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
#include <SushiSYCL/device_info/float_features.hpp>
#include <SushiSYCL/device_info/vector_queries.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/group_progress/progress_guarantee.hpp>
#include <SushiSYCL/group_progress/progress_queries.hpp>
#include <SushiSYCL/intel_device_info/intel_aspects.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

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

TEST(Small_GpuTraits, HasAnAspectForWhatTheDriverTellsAlone)
{
    GpuTraits traits;
    traits.pci_address = "0000:0a:00.0";
    traits.units = {
        .width = 8, .threads = 7, .subslice_units = 8, .slice_subslices = 3, .slices = 2};
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_TRUE(answer(facts, K_ASPECT_PCI_ADDRESS));
    EXPECT_TRUE(answer(facts, K_ASPECT_UNITS));
    EXPECT_EQ(answer(facts, K_UNITS), 48U);
    EXPECT_FALSE(answer(facts, K_ASPECT_FREE_MEMORY));
    EXPECT_FALSE(facts.find(K_ASPECT_DEVICE_UUID.name()).has_value());
    EXPECT_FALSE(facts.find(K_ASPECT_PCI_DEVICE_ID.name()).has_value());
}

TEST(Small_GpuTraits, TellsTheSpeedOfTheMemoryWhenTheDriverKnowsIt)
{
    GpuTraits traits;
    EXPECT_FALSE(gpu_facts(traits).find(K_ASPECT_MEMORY_CLOCK_RATE.name()).has_value());
    EXPECT_FALSE(gpu_facts(traits).find(K_ASPECT_MEMORY_BUS_WIDTH.name()).has_value());
    traits.memory_clock_mhz = 9501;
    traits.memory_bus_bits = 384;
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_TRUE(answer(facts, K_ASPECT_MEMORY_CLOCK_RATE));
    EXPECT_TRUE(answer(facts, K_ASPECT_MEMORY_BUS_WIDTH));
    EXPECT_EQ(answer(facts, K_MEMORY_CLOCK_RATE), 9501U);
    EXPECT_EQ(answer(facts, K_MEMORY_BUS_WIDTH), 384U);
}

TEST(Small_GpuTraits, HasNoVectorOfATypeItHasNot)
{
    GpuTraits traits;
    traits.has_fp64 = false;
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_EQ(answer(facts, K_FLOAT_VECTOR_WIDTH), 1U);
    EXPECT_EQ(answer(facts, K_HALF_VECTOR_WIDTH), 1U);
    EXPECT_EQ(answer(facts, K_LONG_LONG_VECTOR_WIDTH), 1U);
    EXPECT_EQ(answer(facts, K_DOUBLE_VECTOR_WIDTH), 0U);
}

TEST(Small_GpuTraits, KeepsOfIeeeWhatItsInstructionsRound)
{
    const DeviceFacts facts = gpu_facts(GpuTraits{});
    EXPECT_EQ(answer(facts, K_HALF_FEATURES), (std::vector<std::uint64_t>{0, 1, 2, 5}));
    EXPECT_EQ(answer(facts, K_SINGLE_FEATURES), ieee_single_features());
    EXPECT_EQ(answer(facts, K_DOUBLE_FEATURES), ieee_double_features());
}

TEST(Small_GpuTraits, HasNoFeatureOfATypeItHasNot)
{
    GpuTraits traits;
    traits.has_fp16 = false;
    traits.has_fp64 = false;
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_TRUE(answer(facts, K_HALF_FEATURES).empty());
    EXPECT_TRUE(answer(facts, K_DOUBLE_FEATURES).empty());
    EXPECT_FALSE(answer(facts, K_SINGLE_FEATURES).empty());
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

TEST(Small_GpuTraits, PromisesNoProgressTheDriverDoesNotPromise)
{
    GpuTraits traits;
    EXPECT_EQ(answer(gpu_facts(traits), K_WORK_GROUP_PROGRESS), 0U);
    EXPECT_EQ(answer(gpu_facts(traits), K_SUB_GROUP_PROGRESS), 0U);
    traits.work_group_progress = ProgressGuarantee::Parallel;
    traits.sub_group_progress = ProgressGuarantee::Concurrent;
    EXPECT_EQ(answer(gpu_facts(traits), K_WORK_GROUP_PROGRESS), 1U);
    EXPECT_EQ(answer(gpu_facts(traits), K_SUB_GROUP_PROGRESS), 2U);
}

TEST(Small_GpuTraits, ListsWhatTheDeviceImports)
{
    GpuTraits traits;
    EXPECT_FALSE(answer(gpu_facts(traits), K_ASPECT_EXTERNAL_MEMORY));
    EXPECT_FALSE(answer(gpu_facts(traits), K_ASPECT_EXTERNAL_SEMAPHORE));
    traits.memory_kinds = {ExternalMemoryKind::NtHandle};
    traits.semaphore_kinds = {ExternalSemaphoreKind::NtHandle,
                              ExternalSemaphoreKind::TimelineNtHandle};
    const DeviceFacts facts = gpu_facts(traits);
    EXPECT_TRUE(answer(facts, K_ASPECT_EXTERNAL_MEMORY));
    EXPECT_TRUE(answer(facts, K_ASPECT_EXTERNAL_SEMAPHORE));
    EXPECT_EQ(answer(facts, K_EXTERNAL_MEMORY_KINDS), std::vector<std::uint64_t>{1});
    EXPECT_EQ(answer(facts, K_EXTERNAL_SEMAPHORE_KINDS), (std::vector<std::uint64_t>{1, 4}));
}
