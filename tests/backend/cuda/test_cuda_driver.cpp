/**************************************************************************/
/* test_cuda_driver.cpp                                                   */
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
 * @file test_cuda_driver.cpp
 * @brief Tests what the CUDA backend tells the driver, over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_driver.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "fake_cuda.hpp"

using namespace SushiSYCL::CudaBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::MemoryKind;
using SushiSYCL::Runtime::PeerReach;

namespace
{
    /// @brief Opens a device of the fake driver for each test.
    class Small_CudaDriver : public testing::Test
    {
        protected:
            std::shared_ptr<const CudaApi> api_ = fake_cuda();
            std::unique_ptr<GpuDriver> driver_ = CudaDriver::open(api_, 0).value();
            StreamHandle stream_{};
    };
} // namespace

TEST_F(Small_CudaDriver, NamesTheDimensionThatVariesFastestFirst)
{
    const int argument = 5;
    GridLaunch launch;
    launch.counts = {1, 2, 3};
    launch.sizes = {4, 5, 6};
    launch.argument = &argument;
    launch.argument_size = sizeof argument;
    launch.dynamic_local_size = 7;
    ASSERT_EQ(driver_->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(cuda_record().launch, (std::array<unsigned, 7>{3, 2, 1, 6, 5, 4, 7}));
}

TEST_F(Small_CudaDriver, HandsTheBytesOfTheKernelObjectOver)
{
    const std::array<std::byte, 3> argument{std::byte{1}, std::byte{2}, std::byte{3}};
    GridLaunch launch;
    launch.argument = argument.data();
    launch.argument_size = argument.size();
    ASSERT_EQ(driver_->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(cuda_record().argument, std::vector<std::byte>(argument.begin(), argument.end()));
}

TEST_F(Small_CudaDriver, EntersItsContextOnlyWhenAnotherIsCurrent)
{
    ASSERT_TRUE(driver_->create_stream());
    ASSERT_TRUE(driver_->create_stream());
    EXPECT_EQ(cuda_calls_of("context_set_current"), 1U);
    int other = 0;
    cuda_record().current = &other;
    ASSERT_TRUE(driver_->create_stream());
    EXPECT_EQ(cuda_calls_of("context_set_current"), 2U);
}

TEST_F(Small_CudaDriver, TellsAnUnreachedEventFromABrokenOne)
{
    EXPECT_TRUE(driver_->is_reached(EventHandle{}).value());
    cuda_record().failures["event_query"] = 600;
    EXPECT_FALSE(driver_->is_reached(EventHandle{}).value());
    cuda_record().failures["event_query"] = 700;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_->is_reached(EventHandle{}).status(), Status::KernelFault);
}

TEST_F(Small_CudaDriver, CopiesRowsOfMemoryTheDriverDoesNotKnowFromTheHost)
{
    std::array<std::byte, 8> from{};
    std::array<std::byte, 8> to{};
    const auto destination = static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(to.data()));
    cuda_record().memory_types[destination] = K_MEMORY_DEVICE;
    ASSERT_EQ(driver_->copy_rows(stream_, {to.data(), 4, from.data(), 2, 1, 2}), Status::Ok);
    const CudaRowCopy& rows = cuda_record().rows;
    EXPECT_EQ(rows.source_type, K_MEMORY_HOST);
    EXPECT_EQ(rows.source_host, from.data());
    EXPECT_EQ(rows.destination_type, K_MEMORY_DEVICE);
    EXPECT_EQ(rows.destination_device, destination);
    EXPECT_EQ(rows.destination_pitch, 4U);
    EXPECT_EQ(rows.source_pitch, 2U);
}

TEST_F(Small_CudaDriver, SetsInUnitsOfThePattern)
{
    std::array<std::byte, 8> memory{};
    cuda_record().calls.clear();
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 1}, 8), Status::Ok);
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 2}, 4), Status::Ok);
    EXPECT_EQ(driver_->set(stream_, memory.data(), {1, 4}, 2), Status::Ok);
    EXPECT_EQ(cuda_calls_of("memset_d8_async"), 1U);
    EXPECT_EQ(cuda_calls_of("memset_d16_async"), 1U);
    EXPECT_EQ(cuda_calls_of("memset_d32_async"), 1U);
}

TEST_F(Small_CudaDriver, FreesEachKindWithTheCallThatAllocatesIt)
{
    for (const MemoryKind kind : {MemoryKind::Device, MemoryKind::Shared, MemoryKind::Host})
    {
        EXPECT_EQ(driver_->release(kind, driver_->allocate(kind, 64).value()), Status::Ok);
    }
    EXPECT_EQ(cuda_calls_of("mem_alloc"), 1U);
    EXPECT_EQ(cuda_calls_of("mem_alloc_managed"), 1U);
    EXPECT_EQ(cuda_calls_of("mem_free"), 2U);
    EXPECT_EQ(cuda_calls_of("mem_host_alloc"), 1U);
    EXPECT_EQ(cuda_calls_of("mem_free_host"), 1U);
}

TEST_F(Small_CudaDriver, SaysWhichMemoryRanOut)
{
    cuda_record().failures = {{"mem_alloc", 2}, {"mem_host_alloc", 2}};
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_->allocate(MemoryKind::Device, 64).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(driver_->allocate(MemoryKind::Host, 64).status(), Status::OutOfHostMemory);
}

TEST_F(Small_CudaDriver, LogsWhyTheDriverRefusesCode)
{
    cuda_record().failures["module_load_data_ex"] = 218;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_->load_module({}).status(), Status::Unsupported);
    ASSERT_EQ(capture.records().size(), 1U);
    EXPECT_NE(capture.records()[0].message.find("a word ptxas does not know"), std::string::npos);
}

TEST_F(Small_CudaDriver, KnowsTheSizeOfAKernelObjectWhereTheDriverTellsIt)
{
    EXPECT_EQ(driver_->argument_size(FunctionHandle{}), 24U);
    auto older = std::make_shared<CudaApi>(*api_);
    older->func_get_param_info = nullptr;
    const std::unique_ptr<GpuDriver> driver = CudaDriver::open(older, 0).value();
    EXPECT_EQ(driver->argument_size(FunctionHandle{}), std::nullopt);
}

TEST_F(Small_CudaDriver, GivesItsContextBackOnce)
{
    driver_.reset();
    EXPECT_EQ(cuda_calls_of("primary_context_retain"), 1U);
    EXPECT_EQ(cuda_calls_of("primary_context_release"), 1U);
}

TEST_F(Small_CudaDriver, OpensNoDeviceWhoseContextFails)
{
    cuda_record().failures["primary_context_retain"] = 2;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(CudaDriver::open(api_, 0).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(cuda_calls_of("primary_context_release"), 0U);
}

TEST_F(Small_CudaDriver, LaunchesGroupsTogetherWithTheAddressOfTheKernelObject)
{
    const int argument = 5;
    GridLaunch launch;
    launch.counts = {1, 2, 3};
    launch.sizes = {4, 5, 6};
    launch.argument = &argument;
    launch.argument_size = sizeof argument;
    launch.dynamic_local_size = 7;
    ASSERT_EQ(driver_->launch_together(stream_, launch), Status::Ok);
    EXPECT_EQ(cuda_record().launch, (std::array<unsigned, 7>{3, 2, 1, 6, 5, 4, 7}));
    EXPECT_EQ(cuda_record().parameter, &argument);
}

TEST_F(Small_CudaDriver, TellsHowLargeTheGroupsOfAKernelMayBe)
{
    const auto facts = driver_->describe(FunctionHandle{});
    ASSERT_TRUE(facts);
    EXPECT_EQ(facts.value().largest_group, 640U);
    EXPECT_EQ(facts.value().private_bytes, 16U);
    EXPECT_EQ(facts.value().largest_sub_group, 0U);
}

TEST(Small_CudaCooperation, CountsTheGroupsOfAllProcessors)
{
    const std::shared_ptr<const CudaApi> api = fake_cuda();
    EXPECT_FALSE(CudaDriver::open(api, 0).value()->has_cooperative_launch());
    cuda_record().attributes = {{static_cast<int>(CudaAttribute::LaunchesTogether), 1},
                                {static_cast<int>(CudaAttribute::ComputeUnits), 10}};
    const std::unique_ptr<GpuDriver> driver = CudaDriver::open(api, 0).value();
    EXPECT_TRUE(driver->has_cooperative_launch());
    GridLaunch launch;
    launch.sizes = {1, 2, 64};
    EXPECT_EQ(driver->resident_groups(launch).value(), 20U);
}

TEST_F(Small_CudaDriver, MapsAPartOfImportedMemoryAndFreesTheMapping)
{
    auto* const imports = driver_->external_memory();
    ASSERT_NE(imports, nullptr);
    const auto memory = imports->import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    EXPECT_EQ(cuda_record().memory.size, 1024U);
    void* const address = imports->map(memory.value(), {16, 32}).value();
    EXPECT_EQ(address, reinterpret_cast<void*>(K_MAPPED_ADDRESS + 16));
    EXPECT_EQ(imports->unmap(address), Status::Ok);
    EXPECT_EQ(imports->release(memory.value()), Status::Ok);
    EXPECT_EQ(cuda_calls_of("mem_free"), 1U);
    EXPECT_EQ(cuda_calls_of("destroy_external_memory"), 1U);
}

TEST_F(Small_CudaDriver, WaitsForAValueAndSignalsTheNext)
{
    auto* const semaphores = driver_->external_semaphores();
    ASSERT_NE(semaphores, nullptr);
    const auto semaphore = semaphores->import_semaphore({platform_timeline_kind(), {}});
    ASSERT_TRUE(semaphore);
    cuda_record().calls.clear();
    EXPECT_EQ(semaphores->wait(stream_, semaphore.value(), 7), Status::Ok);
    EXPECT_EQ(cuda_record().use.value, 7U);
    EXPECT_EQ(semaphores->signal(stream_, semaphore.value(), 8), Status::Ok);
    EXPECT_EQ(cuda_record().use.value, 8U);
    EXPECT_EQ(semaphores->release(semaphore.value()), Status::Ok);
    EXPECT_EQ(cuda_record().calls,
              (std::vector<std::string>{"wait_external_semaphores", "signal_external_semaphores",
                                        "destroy_external_semaphore"}));
}

TEST_F(Small_CudaDriver, OpensTheMemoryOfAnotherDevice)
{
    cuda_record().device_count = 2;
    const std::unique_ptr<GpuDriver> other = CudaDriver::open(api_, 1).value();
    PeerCalls& peers = *driver_->peers();
    EXPECT_TRUE(peers.can_reach(*other->peers(), PeerReach::Memory).value());
    EXPECT_TRUE(peers.can_reach(*other->peers(), PeerReach::Atomics).value());
    EXPECT_EQ(peers.enable(*other->peers()), Status::Ok);
    EXPECT_NE(cuda_record().peer, nullptr);
    EXPECT_EQ(peers.disable(*other->peers()), Status::Ok);
    EXPECT_EQ(cuda_calls_of("disable_peer_access"), 1U);
}
