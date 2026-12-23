/**************************************************************************/
/* test_device_queries.cpp                                                */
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
 * @file test_device_queries.cpp
 * @brief Tests the answers of the host device to the questions of SYCL.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/device_queries.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <vector>

#include <SushiSYCL/devices/device.hpp>

namespace question = sycl::info::device;

namespace
{
    /// @brief Asks a device nobody has an answer to.
    struct Unanswerable : SushiSYCL::Api::TextQuestion<Unanswerable>
    {
            static constexpr const char* K_QUERY = "no such question";
    };

    /// @brief Returns the device of the host backend.
    sycl::device host_device()
    {
        return sycl::device::get_devices(sycl::info::device_type::cpu).front();
    }
} // namespace

TEST(Medium_DeviceQueries, DescribeTheHost)
{
    const sycl::device cpu = host_device();
    EXPECT_FALSE(cpu.get_info<question::name>().empty());
    EXPECT_FALSE(cpu.get_info<question::driver_version>().empty());
    EXPECT_EQ(cpu.get_info<question::device_type>(), sycl::info::device_type::cpu);
    EXPECT_EQ(cpu.get_info<question::address_bits>(), sizeof(void*) * 8);
    EXPECT_GE(cpu.get_info<question::max_compute_units>(), 1U);
    EXPECT_GE(cpu.get_info<question::global_mem_size>(),
              cpu.get_info<question::max_mem_alloc_size>());
    EXPECT_EQ(cpu.get_info<question::mem_base_addr_align>(), 1024U);
    EXPECT_TRUE(cpu.get_info<question::host_unified_memory>());
}

TEST(Medium_DeviceQueries, TellHowLargeItsWorkGroupsMayBe)
{
    const sycl::device cpu = host_device();
    const std::size_t largest = cpu.get_info<question::max_work_group_size>();
    EXPECT_EQ(cpu.get_info<question::max_work_item_dimensions>(), 3U);
    EXPECT_EQ(cpu.get_info<question::max_work_item_sizes<3>>(),
              sycl::range<3>(largest, largest, largest));
    EXPECT_EQ(cpu.get_info<question::max_work_item_sizes<1>>(), sycl::range<1>(largest));
    EXPECT_EQ(cpu.get_info<question::sub_group_sizes>(), std::vector<std::size_t>{32});
    EXPECT_EQ(cpu.get_info<question::max_num_sub_groups>() * 32, largest);
    EXPECT_GE(cpu.get_info<question::local_mem_size>(), 32768U);
}

TEST(Medium_DeviceQueries, ListTheAspectsTheDeviceSaysItHas)
{
    const sycl::device cpu = host_device();
    const std::vector<sycl::aspect> aspects = cpu.get_info<question::aspects>();
    EXPECT_EQ(std::ranges::count(aspects, sycl::aspect::cpu), 1);
    EXPECT_EQ(std::ranges::count(aspects, sycl::aspect::usm_device_allocations), 1);
    EXPECT_EQ(std::ranges::count(aspects, sycl::aspect::gpu), 0);
    EXPECT_FALSE(cpu.has(sycl::aspect::image));
}

TEST(Medium_DeviceQueries, ThrowWithoutAnAnswer)
{
    try
    {
        static_cast<void>(host_device().get_info<Unanswerable>());
        FAIL() << "the device answered";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
