/**************************************************************************/
/* test_device.cpp                                                        */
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
 * @file test_device.cpp
 * @brief Tests what the host backend finds and what its device answers.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#include <SushiSYCL/host/host_backend.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/vector_queries.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "host_launch.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Small_HostBackend, FindsOnePlatformWithOneDevice)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(6));
    const std::vector<Platform> platforms = backend.find_platforms();
    ASSERT_EQ(platforms.size(), 1U);
    EXPECT_EQ(platforms[0].devices.size(), 1U);
    EXPECT_EQ(backend.name(), "host");
}

TEST(Small_HostBackend, AnswersWithTheFactsOfItsCpu)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(6));
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_DEVICE_KIND).value(), DeviceKind::Cpu);
    EXPECT_EQ(ask(device, K_DEVICE_NAME).value(), "Test CPU");
    EXPECT_EQ(ask(device, K_DEVICE_VENDOR).value(), "AuthenticAMD");
    EXPECT_EQ(ask(device, K_VENDOR_ID).value(), 0x1022U);
    EXPECT_EQ(ask(device, K_DEVICE_VERSION).value(), "x86_64");
    EXPECT_EQ(ask(device, K_DEVICE_ARCHITECTURE).value(),
              SushiSYCL::TargetHost::HostTarget::K_ARCHITECTURE);
    EXPECT_EQ(ask(device, K_MAX_COMPUTE_UNITS).value(), 6U);
    EXPECT_EQ(ask(device, K_GLOBAL_MEMORY_SIZE).value(), K_TEST_MEMORY);
    EXPECT_EQ(ask(device, K_CACHE_SIZE).value(), K_TEST_CACHE);
    EXPECT_EQ(ask(device, K_CACHE_LINE_SIZE).value(), 64U);
    EXPECT_TRUE(ask(device, K_HOST_UNIFIED_MEMORY).value());
    EXPECT_FALSE(ask(device, K_CORRECTS_MEMORY_ERRORS).value());
    EXPECT_EQ(ask(device, K_SUB_GROUP_SIZES).value(), std::vector<std::uint64_t>{32});
    EXPECT_EQ(ask(device, K_MAX_SUB_GROUPS).value() * 32,
              ask(device, K_MAX_WORK_GROUP_SIZE).value());
    EXPECT_EQ(ask(device, K_RANGE_GROUP_SIZE).value(),
              SushiSYCL::TargetHost::HostTarget::K_RANGE_GROUP_SIZE);
    EXPECT_EQ(ask(device, K_RANGE_GROUP_COUNT).value(), 24U);
    EXPECT_TRUE(ask(device, K_ASPECT_USM_SHARED).value());
}

TEST(Small_HostBackend, CountsTheNumbersARegisterOfItsCpuHolds)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(1));
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_MAX_CLOCK_FREQUENCY).value(), 4700U);
    EXPECT_EQ(ask(device, K_CHAR_VECTOR_WIDTH).value(), 32U);
    EXPECT_EQ(ask(device, K_FLOAT_VECTOR_WIDTH).value(), 8U);
    EXPECT_EQ(ask(device, K_DOUBLE_VECTOR_WIDTH).value(), 4U);
    EXPECT_EQ(ask(device, K_HALF_VECTOR_WIDTH).value(), 16U);
}

TEST(Small_HostBackend, NamesNoVendorItHasNoNumberFor)
{
    SushiSYCL::CpuInfo cpu = test_cpu(1);
    cpu.vendor = "unknown";
    SushiSYCL::HostBackend::HostBackend backend(cpu);
    const std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), K_VENDOR_ID).value(), 0U);
}

TEST(Small_HostBackend, TakesEveryOrderAndScopeOfAtomics)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(1));
    const std::vector<Platform> platforms = backend.find_platforms();
    const Device& device = *platforms.at(0).devices.at(0);
    EXPECT_EQ(ask(device, K_ATOMIC_ORDERS).value().size(), 5U);
    EXPECT_EQ(ask(device, K_FENCE_ORDERS).value(), ask(device, K_ATOMIC_ORDERS).value());
    EXPECT_EQ(ask(device, K_ATOMIC_SCOPES).value().size(), 5U);
    EXPECT_EQ(ask(device, K_FENCE_SCOPES).value(), ask(device, K_ATOMIC_SCOPES).value());
    EXPECT_FALSE(ask(device, K_HAS_OWN_LOCAL_MEMORY).value());
}

TEST(Small_HostBackend, DoesNotKnowAQueryOfAnotherBackend)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(1));
    const std::vector<Platform> platforms = backend.find_platforms();
    EXPECT_EQ(ask(*platforms.at(0).devices.at(0), DeviceQuery<bool>("cuda::warp")).status(),
              Status::Unsupported);
}
