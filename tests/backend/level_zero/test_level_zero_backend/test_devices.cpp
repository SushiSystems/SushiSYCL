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
 * @brief Tests which devices the Level Zero backend lists, over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/float_features.hpp>
#include <SushiSYCL/intel_device_info/intel_aspects.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>
#include <SushiSYCL/target_spirv/spirv_kernel_object.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

#include "fake_level_zero.hpp"

using namespace SushiSYCL::Runtime;

TEST(Small_LevelZeroBackend, ListsNothingOnAMachineWithoutLevelZero)
{
    SushiSYCL::LevelZeroBackend::LevelZeroBackend backend(
        []
        {
            return SushiSYCL::LevelZeroBackend::LoadedLevelZeroApi{nullptr, "no loader"};
        });
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_LevelZeroBackend, ListsAGpuWithWhatTheDriverTells)
{
    auto backend = fake_level_zero_backend();
    const std::vector<Platform> platforms = backend.find_platforms();
    ASSERT_EQ(platforms.size(), 1U);
    EXPECT_EQ(platforms[0].version, "1.6.33578");
    const Device& device = *platforms[0].devices.at(0);
    EXPECT_EQ(ask(device, K_DEVICE_NAME).value(), "Test GPU");
    EXPECT_EQ(ask(device, K_MAX_ALLOCATION_SIZE).value(), 4096U);
    EXPECT_EQ(ask(device, K_SUB_GROUP_SIZES).value(), (std::vector<std::uint64_t>{16, 32}));
    EXPECT_EQ(ask(device, K_MAX_WORK_ITEM_SIZES).value(),
              (std::vector<std::uint64_t>{256, 512, 512}));
}

TEST(Small_LevelZeroBackend, NamesTheArchitectureByTheVersionOfTheGraphics)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().graphics = 12U << 22 | 55U << 14 | 8U;
    std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_DEVICE_ARCHITECTURE).value(),
              SushiSYCL::architecture_number(SushiSYCL::ArchitectureFamily::Intel, 12, 55, 8));
    level_zero_record().graphics = 0;
    platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_DEVICE_ARCHITECTURE).value(), 0U);
}

TEST(Small_LevelZeroBackend, CountsThePartsOfAGpu)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().device.device_id = 0x56a0;
    level_zero_record().device.slices = 8;
    level_zero_record().device.slice_subslices = 4;
    level_zero_record().device.subslice_units = 16;
    level_zero_record().device.unit_threads = 8;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_UNITS).value(), 512U);
    EXPECT_EQ(ask(device, K_UNIT_THREADS).value(), 8U);
    EXPECT_EQ(ask(device, K_PCI_DEVICE_ID).value(), 0x56a0U);
    EXPECT_EQ(ask(device, K_PCI_ADDRESS).value(), "0000:0b:00.0");
    EXPECT_FALSE(ask(device, K_ASPECT_FREE_MEMORY).value());
}

TEST(Small_LevelZeroBackend, TellsTheSlowestClockAndTheNarrowestBusOfItsMemories)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().device.clock_rate = 2400;
    level_zero_record().memories.resize(2);
    level_zero_record().memories[0].clock_rate = 2000;
    level_zero_record().memories[0].bus_width = 256;
    level_zero_record().memories[0].bytes = 4096;
    level_zero_record().memories[1].clock_rate = 2500;
    level_zero_record().memories[1].bus_width = 64;
    level_zero_record().memories[1].bytes = 1024;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_MAX_CLOCK_FREQUENCY).value(), 2400U);
    EXPECT_EQ(ask(device, K_MEMORY_CLOCK_RATE).value(), 2000U);
    EXPECT_EQ(ask(device, K_MEMORY_BUS_WIDTH).value(), 64U);
    EXPECT_EQ(ask(device, K_GLOBAL_MEMORY_SIZE).value(), 5120U);
}

TEST(Small_LevelZeroBackend, SaysWhenAGpuHasNoDouble)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().module_flags = SushiSYCL::LevelZeroBackend::K_MODULE_FP16;
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_TRUE(ask(device, K_ASPECT_FP16).value());
    EXPECT_FALSE(ask(device, K_ASPECT_FP64).value());
}

TEST(Small_LevelZeroBackend, LeavesOutADeviceThatIsNoGpu)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().device.kind = 2;
    EXPECT_TRUE(backend.find_platforms().empty());
}

TEST(Small_LevelZeroBackend, NamesADriverThatIsTooOld)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().api_version = 0x10006;
    const SushiLog::LogCapture capture;
    EXPECT_TRUE(backend.find_platforms().empty());
    ASSERT_FALSE(capture.records().empty());
    EXPECT_NE(capture.records()[0].message.find("Level Zero 1.6"), std::string::npos);
}

TEST(Small_LevelZeroBackend, TellsWhatTheDriverSaysOfEachTypesArithmetic)
{
    auto backend = fake_level_zero_backend();
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_HALF_FEATURES).value(), (std::vector<std::uint64_t>{0, 1, 2}));
    EXPECT_EQ(ask(device, K_SINGLE_FEATURES).value(), SushiSYCL::Runtime::ieee_single_features());
    EXPECT_EQ(ask(device, K_DOUBLE_FEATURES).value(), SushiSYCL::Runtime::ieee_double_features());
}

TEST(Small_LevelZeroBackend, TellsTheSmallerLimitOfTheDriverAndTheTarget)
{
    auto backend = fake_level_zero_backend();
    level_zero_record().argument_bytes = 1024;
    EXPECT_EQ(ask(*backend.find_platforms().at(0).devices.at(0), K_MAX_KERNEL_OBJECT_SIZE).value(),
              1024U);
    level_zero_record().argument_bytes = 8192;
    EXPECT_EQ(ask(*backend.find_platforms().at(0).devices.at(0), K_MAX_KERNEL_OBJECT_SIZE).value(),
              SushiSYCL::TargetSpirv::K_SPIRV_KERNEL_OBJECT_BYTES);
}
