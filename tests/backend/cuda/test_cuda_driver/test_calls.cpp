/**************************************************************************/
/* test_calls.cpp                                                         */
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
 * @file test_calls.cpp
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
using SushiSYCL::Runtime::PeerReach;

namespace
{
    /// @brief Opens a device of the fake driver for each test.
    class Small_CudaDriver : public testing::Test
    {
        protected:
            std::shared_ptr<const CudaApi> api_ = fake_cuda();
            GpuDriver driver_ = open_cuda_driver(api_, 0).value();
            StreamHandle stream_{};
    };
} // namespace

TEST_F(Small_CudaDriver, EndsTheOptionsOfALaunchWithCudasOwnWord)
{
    const std::array<std::byte, 3> argument{std::byte{1}, std::byte{2}, std::byte{3}};
    GridLaunch launch;
    launch.argument = argument.data();
    launch.argument_size = argument.size();
    cuda_record().launch_end = 1;
    ASSERT_EQ(driver_.streams->launch(stream_, launch), Status::Ok);
    EXPECT_EQ(cuda_record().argument, std::vector<std::byte>(argument.begin(), argument.end()));
    EXPECT_EQ(cuda_record().launch_end, 0U);
}

TEST_F(Small_CudaDriver, EntersItsContextOnlyWhenAnotherIsCurrent)
{
    ASSERT_TRUE(driver_.streams->create_stream());
    ASSERT_TRUE(driver_.streams->create_stream());
    EXPECT_EQ(cuda_record().calls_of("context_set_current"), 1U);
    int other = 0;
    cuda_record().current = &other;
    ASSERT_TRUE(driver_.streams->create_stream());
    EXPECT_EQ(cuda_record().calls_of("context_set_current"), 2U);
}

TEST_F(Small_CudaDriver, CopiesRowsOfMemoryTheDriverDoesNotKnowFromTheHost)
{
    std::array<std::byte, 8> from{};
    std::array<std::byte, 8> to{};
    const auto destination = static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(to.data()));
    cuda_record().memory_types[destination] = K_MEMORY_DEVICE;
    ASSERT_EQ(driver_.streams->copy_rows(stream_, {to.data(), 4, from.data(), 2, 1, 2}),
              Status::Ok);
    const CudaRowCopy& rows = cuda_record().rows;
    EXPECT_EQ(rows.source_type, K_MEMORY_HOST);
    EXPECT_EQ(rows.source_host, from.data());
    EXPECT_EQ(rows.destination_type, K_MEMORY_DEVICE);
    EXPECT_EQ(rows.destination_device, destination);
    EXPECT_EQ(rows.destination_pitch, 4U);
    EXPECT_EQ(rows.source_pitch, 2U);
}

TEST_F(Small_CudaDriver, LogsWhyTheDriverRefusesCode)
{
    cuda_record().failures["module_load_data_ex"] = 218;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(driver_.modules->load_module({}).status(), Status::Unsupported);
    ASSERT_EQ(capture.records().size(), 1U);
    EXPECT_NE(capture.records()[0].message.find("a word ptxas does not know"), std::string::npos);
}

TEST_F(Small_CudaDriver, KnowsTheSizeOfAKernelObjectWhereTheDriverTellsIt)
{
    EXPECT_EQ(driver_.modules->argument_size(FunctionHandle{}), 24U);
    auto older = std::make_shared<CudaApi>(*api_);
    older->func_get_param_info = nullptr;
    const GpuDriver driver = open_cuda_driver(older, 0).value();
    EXPECT_EQ(driver.modules->argument_size(FunctionHandle{}), std::nullopt);
}

TEST_F(Small_CudaDriver, AllowsAKernelTheLocalMemoryItsVariablesLeave)
{
    cuda_record().attributes = {{static_cast<int>(CudaAttribute::LocalMemory), 102400},
                                {static_cast<int>(CudaAttribute::DriverLocalMemory), 1024}};
    const GpuDriver driver = open_cuda_driver(api_, 0).value();

    ASSERT_TRUE(driver.modules->find_function(ModuleHandle{}, "kernel"));

    // The fake driver counts 16 bytes of variables in every kernel.
    EXPECT_EQ(cuda_record().kernel_limits[K_DYNAMIC_LOCAL_BYTES], 102400 - 1024 - 16);
}

TEST_F(Small_CudaDriver, AllowsNothingToAKernelTheModuleLacks)
{
    cuda_record().failures["module_get_function"] = 500;
    const SushiLog::LogCapture capture;

    EXPECT_FALSE(driver_.modules->find_function(ModuleHandle{}, "kernel"));
    EXPECT_EQ(cuda_record().calls_of("func_set_attribute"), 0U);
}

TEST_F(Small_CudaDriver, FindsNoKernelThatIsRefusedItsLocalMemory)
{
    cuda_record().failures["func_set_attribute"] = 700;
    const SushiLog::LogCapture capture;

    EXPECT_EQ(driver_.modules->find_function(ModuleHandle{}, "kernel").status(),
              Status::KernelFault);
}

TEST_F(Small_CudaDriver, GivesItsContextBackOnce)
{
    driver_ = {};
    EXPECT_EQ(cuda_record().calls_of("primary_context_retain"), 1U);
    EXPECT_EQ(cuda_record().calls_of("primary_context_release"), 1U);
}

TEST_F(Small_CudaDriver, OpensNoDeviceWhoseContextFails)
{
    cuda_record().failures["primary_context_retain"] = 2;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(open_cuda_driver(api_, 0).status(), Status::OutOfDeviceMemory);
    EXPECT_EQ(cuda_record().calls_of("primary_context_release"), 0U);
}

TEST_F(Small_CudaDriver, MapsAPartOfImportedMemoryAndFreesTheMapping)
{
    auto* const imports = driver_.external_memory.get();
    ASSERT_NE(imports, nullptr);
    const auto memory = imports->import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    EXPECT_EQ(cuda_record().memory.size, 1024U);
    void* const address = imports->map(memory.value(), {16, 32}).value();
    EXPECT_EQ(address, cuda_record().shared.data() + 16);
    EXPECT_EQ(imports->unmap(address), Status::Ok);
    EXPECT_EQ(imports->release(memory.value()), Status::Ok);
    EXPECT_EQ(cuda_record().calls_of("mem_free"), 1U);
    EXPECT_EQ(cuda_record().calls_of("destroy_external_memory"), 1U);
}

TEST_F(Small_CudaDriver, OpensTheMemoryOfAnotherDevice)
{
    cuda_record().device_count = 2;
    const GpuDriver other = open_cuda_driver(api_, 1).value();
    PeerCalls& peers = *driver_.peers;
    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Memory).value());
    EXPECT_TRUE(peers.can_reach(other.peers->device(), PeerReach::Atomics).value());
    EXPECT_EQ(peers.enable(other.peers->device()), Status::Ok);
    EXPECT_NE(cuda_record().peer, nullptr);
    EXPECT_EQ(peers.disable(other.peers->device()), Status::Ok);
    EXPECT_EQ(cuda_record().calls_of("disable_peer_access"), 1U);
}
