/**************************************************************************/
/* test_hip_driver.cpp                                                    */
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
 * @file test_hip_driver.cpp
 * @brief Tests what the HIP backend tells HIP, over a runtime that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "fake_hip.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::MemoryKind;
using SushiSYCL::Runtime::PeerReach;

namespace
{
    /// @brief Opens a device of the fake runtime for each test.
    class Small_HipDriver : public testing::Test
    {
        protected:
            std::shared_ptr<const HipApi> api_ = fake_hip();
            std::unique_ptr<GpuDriver> driver_ = HipDriver::open(api_, 0).value();
            StreamHandle stream_{};
    };
} // namespace

TEST_F(Small_HipDriver, NamesTheDimensionThatVariesFastestFirst)
{
    const int argument = 5;
    GridLaunch launch;
    launch.counts = {1, 2, 3};
    launch.sizes = {4, 5, 6};
    launch.argument = &argument;
    launch.argument_size = sizeof argument;
    launch.dynamic_local_size = 7;
    ASSERT_EQ(driver_->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(hip_record().launch, (std::array<unsigned, 7>{3, 2, 1, 6, 5, 4, 7}));
}

TEST_F(Small_HipDriver, EndsTheOptionsOfALaunchWithHipsOwnWord)
{
    const std::array<std::byte, 2> argument{std::byte{1}, std::byte{2}};
    GridLaunch launch;
    launch.argument = argument.data();
    launch.argument_size = argument.size();
    ASSERT_EQ(driver_->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(hip_record().argument, std::vector<std::byte>(argument.begin(), argument.end()));
    // HIP_LAUNCH_PARAM_END is 3, where CUDA's word is 0.
    EXPECT_EQ(hip_record().launch_end, 3U);
}

TEST_F(Small_HipDriver, EntersItsDeviceOnlyWhenAnotherIsCurrent)
{
    hip_record().calls.clear();
    ASSERT_TRUE(driver_->create_stream());
    EXPECT_EQ(hip_calls_of("set_device"), 0U);
    hip_record().current = 1;
    ASSERT_TRUE(driver_->create_stream());
    EXPECT_EQ(hip_calls_of("set_device"), 1U);
    EXPECT_EQ(hip_record().current, 0);
}

TEST_F(Small_HipDriver, TellsAnUnreachedEventFromABrokenOne)
{
    EXPECT_TRUE(driver_->is_reached(EventHandle{}).value());
    hip_record().failures["event_query"] = 600;
    EXPECT_FALSE(driver_->is_reached(EventHandle{}).value());
    hip_record().failures["event_query"] = 700;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_->is_reached(EventHandle{}).status(), Status::KernelFault);
}

TEST_F(Small_HipDriver, CopiesRowsWithBothPitches)
{
    std::array<std::byte, 8> from{};
    std::array<std::byte, 8> to{};
    ASSERT_EQ(driver_->copy_rows(stream_, {to.data(), 4, from.data(), 2, 1, 2}), Status::Ok);
    EXPECT_EQ(hip_record().rows, (std::array<std::size_t, 4>{4, 2, 1, 2}));
}

TEST_F(Small_HipDriver, SetsInUnitsOfThePattern)
{
    std::array<std::byte, 8> memory{};
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 1}, 8), Status::Ok);
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 2}, 4), Status::Ok);
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 4}, 2), Status::Ok);
    EXPECT_EQ(hip_calls_of("memset_d8_async"), 1U);
    EXPECT_EQ(hip_calls_of("memset_d16_async"), 1U);
    EXPECT_EQ(hip_calls_of("memset_d32_async"), 1U);
}

TEST_F(Small_HipDriver, FreesEachKindWithTheCallThatAllocatesIt)
{
    for (const MemoryKind kind : {MemoryKind::Device, MemoryKind::Shared, MemoryKind::Host})
    {
        EXPECT_EQ(driver_->release(kind, driver_->allocate(kind, 64).value()), Status::Ok);
    }
    EXPECT_EQ(hip_calls_of("malloc_device"), 1U);
    EXPECT_EQ(hip_calls_of("malloc_managed"), 1U);
    EXPECT_EQ(hip_calls_of("free_device"), 2U);
    EXPECT_EQ(hip_calls_of("host_malloc"), 1U);
    EXPECT_EQ(hip_calls_of("host_free"), 1U);
}

TEST_F(Small_HipDriver, SaysWhichMemoryRanOut)
{
    hip_record().failures = {{"malloc_device", 2}, {"host_malloc", 2}};
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_->allocate(MemoryKind::Device, 64).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(driver_->allocate(MemoryKind::Host, 64).status(), Status::OutOfHostMemory);
}

TEST_F(Small_HipDriver, OpensNoDeviceHipRefuses)
{
    hip_record().failures["set_device"] = 101;
    const SushiLog::LogCapture capture;
    EXPECT_FALSE(HipDriver::open(api_, 3));
}

TEST_F(Small_HipDriver, LaunchesGroupsTogetherWithTheAddressOfTheKernelObject)
{
    const int argument = 5;
    GridLaunch launch;
    launch.counts = {1, 2, 3};
    launch.sizes = {4, 5, 6};
    launch.argument = &argument;
    launch.argument_size = sizeof argument;
    launch.dynamic_local_size = 7;
    ASSERT_EQ(driver_->launch_together(stream_, launch), Status::Ok);
    EXPECT_EQ(hip_record().launch, (std::array<unsigned, 7>{3, 2, 1, 6, 5, 4, 7}));
    EXPECT_EQ(hip_record().parameter, &argument);
}

TEST_F(Small_HipDriver, TellsHowLargeTheGroupsOfAKernelMayBe)
{
    const auto facts = driver_->describe(FunctionHandle{});
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts.value().largest_group, 640U);
    EXPECT_EQ(facts.value().private_bytes, 16U);
    EXPECT_EQ(facts.value().largest_sub_group, 0U);
}

TEST(Small_HipCooperation, CountsTheGroupsOfAllProcessors)
{
    const std::shared_ptr<const HipApi> api = fake_hip();
    EXPECT_FALSE(HipDriver::open(api, 0).value()->has_cooperative_launch());
    hip_record().attributes = {{static_cast<int>(HipAttribute::LaunchesTogether), 1},
                               {static_cast<int>(HipAttribute::ComputeUnits), 10}};
    const std::unique_ptr<GpuDriver> driver = HipDriver::open(api, 0).value();
    EXPECT_TRUE(driver->has_cooperative_launch());
    GridLaunch launch;
    launch.sizes = {1, 2, 64};
    EXPECT_EQ(driver->resident_groups(launch).value(), 20U);
}

TEST_F(Small_HipDriver, MapsAPartOfImportedMemoryAndFreesTheMapping)
{
    auto* const imports = driver_->external_memory();
    ASSERT_NE(imports, nullptr);
    const auto memory = imports->import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    EXPECT_EQ(hip_record().memory.size, 1024U);
    void* const address = imports->map(memory.value(), {16, 32}).value();
    EXPECT_EQ(address, hip_record().shared.data() + 16);
    EXPECT_EQ(imports->unmap(address), Status::Ok);
    EXPECT_EQ(imports->release(memory.value()), Status::Ok);
    EXPECT_EQ(hip_calls_of("free_device"), 1U);
    EXPECT_EQ(hip_calls_of("destroy_external_memory"), 1U);
}

TEST_F(Small_HipDriver, WaitsForAValueAndSignalsTheNext)
{
    auto* const semaphores = driver_->external_semaphores();
    if (semaphores == nullptr)
    {
        GTEST_SKIP() << "HIP imports no semaphore on this platform";
    }
    const auto semaphore = semaphores->import_semaphore({platform_binary_kind(), {}});
    ASSERT_TRUE(semaphore);
    hip_record().calls.clear();
    EXPECT_EQ(semaphores->wait(stream_, semaphore.value(), 7), Status::Ok);
    EXPECT_EQ(hip_record().use.value, 7U);
    EXPECT_EQ(semaphores->signal(stream_, semaphore.value(), 8), Status::Ok);
    EXPECT_EQ(hip_record().use.value, 8U);
    EXPECT_EQ(semaphores->release(semaphore.value()), Status::Ok);
    EXPECT_EQ(hip_record().calls,
              (std::vector<std::string>{"wait_external_semaphores", "signal_external_semaphores",
                                        "destroy_external_semaphore"}));
}

TEST_F(Small_HipDriver, OpensTheMemoryOfAnotherDevice)
{
    hip_record().gpus.emplace_back("gfx1036");
    const std::unique_ptr<GpuDriver> other = HipDriver::open(api_, 1).value();
    PeerCalls& peers = *driver_->peers();
    EXPECT_TRUE(peers.can_reach(*other->peers(), PeerReach::Memory).value());
    EXPECT_TRUE(peers.can_reach(*other->peers(), PeerReach::Atomics).value());
    EXPECT_EQ(peers.enable(*other->peers()), Status::Ok);
    EXPECT_EQ(hip_record().peer, 1);
    EXPECT_EQ(peers.disable(*other->peers()), Status::Ok);
    EXPECT_EQ(hip_calls_of("disable_peer_access"), 1U);
}
