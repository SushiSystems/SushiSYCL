/**************************************************************************/
/* test_devices.cpp                                                       */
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
 * @file test_devices.cpp
 * @brief Tests which devices the CUDA backend lists, over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_backend.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/intel_device_info/intel_aspects.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>
#include <SushiSYCL/matrix_products/matrix_product_queries.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_nvptx/nvptx_kernel_object.hpp>

#include "fake_cuda.hpp"

using namespace SushiSYCL::CudaBackend;
using namespace SushiSYCL::Runtime;

TEST(Small_CudaBackend, ListsNothingOnAMachineWithoutTheDriver)
{
    CudaBackend backend(
        []
        {
            return LoadedCudaApi{nullptr, "no driver"};
        });
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_CudaBackend, ListsNothingWhenTheDriverFindsNoDevice)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    cuda_record().device_count = 0;
    EXPECT_TRUE(backend.find_platforms().empty());
    cuda_record().device_count = 1;
    cuda_record().failures["init"] = 100;
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_CudaBackend, ListsEachDeviceWithWhatTheDriverTells)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    cuda_record().device_count = 2;
    cuda_record().attributes = {{static_cast<int>(CudaAttribute::ArchitectureMajor), 8},
                                {static_cast<int>(CudaAttribute::ArchitectureMinor), 6}};
    const std::vector<Platform> platforms = backend.find_platforms();
    ASSERT_EQ(platforms.size(), 1U);
    EXPECT_EQ(platforms[0].version, "CUDA 12.6");
    ASSERT_EQ(platforms[0].devices.size(), 2U);
    const Device& device = *platforms[0].devices[1];
    EXPECT_EQ(ask(device, K_DEVICE_NAME).value(), "Test GPU");
    EXPECT_EQ(ask(device, K_DEVICE_VERSION).value(), "8.6");
    EXPECT_EQ(ask(device, K_DEVICE_ARCHITECTURE).value(),
              SushiSYCL::architecture_number(SushiSYCL::ArchitectureFamily::Nvidia, 8, 6));
    EXPECT_EQ(ask(device, K_PCI_ADDRESS).value(), "0000:0c:00.0");
    EXPECT_EQ(ask(device, K_DEVICE_UUID).value(), std::vector<std::uint64_t>(16, 0xa1));
}

TEST(Small_CudaBackend, LacksTheAspectOfWhatTheDriverRefusesToTell)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    cuda_record().failures = {{"device_get_uuid", 801}};
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_FALSE(ask(device, K_ASPECT_DEVICE_UUID).has_value());
    EXPECT_FALSE(ask(device, K_DEVICE_UUID).has_value());
    EXPECT_TRUE(ask(device, K_ASPECT_PCI_ADDRESS).value());
}

TEST(Small_CudaBackend, TellsTheLargestLocalMemoryAKernelMayBeAllowed)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    cuda_record().attributes = {{static_cast<int>(CudaAttribute::LocalMemory), 102400},
                                {static_cast<int>(CudaAttribute::DriverLocalMemory), 1024}};
    const std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_LOCAL_MEMORY_SIZE).value(), 102400U - 1024U);
}

TEST(Small_CudaBackend, TellsTheKernelObjectItsKernelsMayHave)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    const std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_MAX_KERNEL_OBJECT_SIZE).value(),
              SushiSYCL::TargetNvptx::K_NVPTX_KERNEL_OBJECT_BYTES);
}

TEST(Small_CudaBackend, AsksTheDriverForFreeMemoryEachTime)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    int own_context = 0;
    cuda_record().current = &own_context;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_TRUE(ask(device, K_ASPECT_FREE_MEMORY).value());
    cuda_record().free_bytes = 4096;
    EXPECT_EQ(ask(device, K_FREE_MEMORY).value(), 4096U);
    cuda_record().free_bytes = 1024;
    EXPECT_EQ(ask(device, K_FREE_MEMORY).value(), 1024U);
    EXPECT_EQ(cuda_record().current, &own_context);
    EXPECT_EQ(cuda_record().calls_of("primary_context_release"), cuda_record().calls_of("primary_context_retain"));
}

TEST(Small_CudaBackend, OffersMatrixProductsFromComputeCapability7On)
{
    CudaBackend backend(
        [api = fake_cuda()]
        {
            return LoadedCudaApi{api, {}};
        });
    cuda_record().device_count = 1;
    int& architecture =
        cuda_record().attributes[static_cast<int>(CudaAttribute::ArchitectureMajor)];
    architecture = 6;
    EXPECT_EQ(ask(*backend.find_platforms()[0].devices[0], K_HALF_PRODUCT_EDGE).value(), 0U);
    architecture = 7;
    EXPECT_EQ(ask(*backend.find_platforms()[0].devices[0], K_HALF_PRODUCT_EDGE).value(), 16U);
}
