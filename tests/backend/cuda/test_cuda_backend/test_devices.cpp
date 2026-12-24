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
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/matrix_products/matrix_product_queries.hpp>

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
