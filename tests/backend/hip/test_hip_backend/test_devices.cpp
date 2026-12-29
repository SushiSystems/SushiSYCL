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
 * @brief Tests which devices the HIP backend lists, over a runtime that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_backend.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_kernel_object.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

#include "fake_hip.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::Runtime;

namespace
{
    /// @brief Returns a backend over the fake runtime.
    SushiSYCL::HipBackend::HipBackend fake_backend()
    {
        return SushiSYCL::HipBackend::HipBackend(
            [api = fake_hip()]
            {
                return LoadedHipApi{api, {}};
            });
    }
} // namespace

TEST(Small_HipBackend, ListsNothingOnAMachineWithoutHip)
{
    SushiSYCL::HipBackend::HipBackend backend(
        []
        {
            return LoadedHipApi{nullptr, "no HIP"};
        });
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_HipBackend, ListsNothingWhenHipFindsNoDevice)
{
    auto backend = fake_backend();
    hip_record().failures["init"] = 100;
    EXPECT_TRUE(backend.find_platforms().empty());
    hip_record().failures.clear();
    hip_record().gpus.clear();
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_HipBackend, NamesTheArchitectureWithoutItsFeatures)
{
    auto backend = fake_backend();
    hip_record().gpus = {"gfx1036:xnack-"};
    const std::vector<Platform> platforms = backend.find_platforms();
    ASSERT_EQ(platforms.size(), 1U);
    EXPECT_EQ(platforms[0].version, "HIP 6.2");
    EXPECT_EQ(ask(*platforms[0].devices.at(0), K_DEVICE_VERSION).value(), "gfx1036");
    EXPECT_EQ(ask(*platforms[0].devices.at(0), K_DEVICE_ARCHITECTURE).value(),
              SushiSYCL::architecture_number(SushiSYCL::ArchitectureFamily::Amd, 10, 3, 6));
}

TEST(Small_HipBackend, TellsTheKernelObjectItsKernelsMayHave)
{
    auto backend = fake_backend();
    const std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_MAX_KERNEL_OBJECT_SIZE).value(),
              SushiSYCL::TargetAmdgcn::K_AMDGCN_KERNEL_OBJECT_BYTES);
}

TEST(Small_HipBackend, TellsOneDeviceFromAnother)
{
    auto backend = fake_backend();
    hip_record().gpus = {"gfx1036", "gfx1100"};
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(1);
    EXPECT_EQ(ask(device, K_PCI_ADDRESS).value(), "0000:0c:00.0");
    EXPECT_EQ(ask(device, K_DEVICE_UUID).value(), std::vector<std::uint64_t>(16, 0xa1));
}

TEST(Small_HipBackend, AsksForFreeMemoryOnTheDeviceAndPutsTheOldOneBack)
{
    auto backend = fake_backend();
    hip_record().gpus = {"gfx1036", "gfx1100"};
    const std::vector<Platform> platforms = backend.find_platforms();
    hip_record().free_bytes = 4096;
    EXPECT_EQ(ask(*platforms.at(0).devices.at(1), K_FREE_MEMORY).value(), 4096U);
    EXPECT_EQ(hip_record().current, 0);
    EXPECT_EQ(hip_record().calls_of("set_device"), 2U);
}

TEST(Small_HipBackend, OffersSharedMemoryOnAGpuWithoutManagedPages)
{
    auto backend = fake_backend();
    hip_record().attributes[static_cast<int>(HipAttribute::HasManagedMemory)] = 0;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_TRUE(ask(device, K_ASPECT_USM_SHARED).value());
    EXPECT_FALSE(ask(device, K_ASPECT_USM_ATOMIC_SHARED).value());
}

TEST(Small_HipBackend, LeavesOutAGpuWhoseWavesTheKernelsDoNotFit)
{
    auto backend = fake_backend();
    hip_record().attributes[static_cast<int>(HipAttribute::SubGroupSize)] = 64;
    EXPECT_TRUE(backend.find_platforms().empty());
}
