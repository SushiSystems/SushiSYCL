/**************************************************************************/
/* test_memory_descriptors.cpp                                            */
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
 * @file test_memory_descriptors.cpp
 * @brief Tests that the descriptor asks by the runtime's name and that the host has no answer.
 * @author Mustafa Garip
 * @see tests/extension/intel_descriptors/README.md
 */

#include <SushiSYCL/intel_descriptors/memory_descriptors.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include <SushiSYCL/devices/device_queries.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>

#include "gpu_device_test.hpp"
#include "missing_answer.hpp"

namespace descriptors = sycl::ext::intel::info::device;

static_assert(SushiSYCL::Runtime::K_FREE_MEMORY.name() == descriptors::free_memory::K_QUERY);
static_assert(SushiSYCL::Runtime::K_MEMORY_CLOCK_RATE.name() ==
              descriptors::memory_clock_rate::K_QUERY);
static_assert(SushiSYCL::Runtime::K_MEMORY_BUS_WIDTH.name() ==
              descriptors::memory_bus_width::K_QUERY);

TEST(Medium_MemoryDescriptors, NeedTheirAspects)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_free_memory));
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_max_mem_bandwidth));
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_memory_clock_rate));
    EXPECT_FALSE(cpu.has(sycl::aspect::ext_intel_memory_bus_width));
    EXPECT_EQ(refusal_of<descriptors::free_memory>(), sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of<descriptors::max_mem_bandwidth>(), sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of<descriptors::memory_clock_rate>(), sycl::errc::feature_not_supported);
    EXPECT_EQ(refusal_of<descriptors::memory_bus_width>(), sycl::errc::feature_not_supported);
}

/// @brief Asks the GPU of the machine.
using Large_MemoryDescriptors = DescriptorChecks::GpuDeviceTest;

TEST_F(Large_MemoryDescriptors, CountNoMoreFreeMemoryThanTheDeviceHas)
{
    ASSERT_TRUE(device().has(sycl::aspect::ext_intel_free_memory));
    const std::uint64_t free_bytes = device().get_info<descriptors::free_memory>();
    EXPECT_GT(free_bytes, 0U);
    EXPECT_LE(free_bytes, device().get_info<sycl::info::device::global_mem_size>());
}
