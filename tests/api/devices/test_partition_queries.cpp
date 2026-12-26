/**************************************************************************/
/* test_partition_queries.cpp                                             */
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
 * @file test_partition_queries.cpp
 * @brief Tests what a device that cannot be split tells about its parts.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/partition_queries.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>

#include "host_device.hpp"

namespace question = sycl::info::device;

TEST(Medium_PartitionQueries, TellThatTheDeviceCannotBeSplit)
{
    const sycl::device cpu = host_device();
    EXPECT_EQ(cpu.get_info<question::partition_max_sub_devices>(), 0U);
    EXPECT_TRUE(cpu.get_info<question::partition_properties>().empty());
    EXPECT_TRUE(cpu.get_info<question::partition_affinity_domains>().empty());
}

TEST(Medium_PartitionQueries, TellThatTheDeviceIsNoPartOfAnother)
{
    const sycl::device cpu = host_device();
    EXPECT_EQ(cpu.get_info<question::partition_type_property>(),
              sycl::info::partition_property::no_partition);
    EXPECT_EQ(cpu.get_info<question::partition_type_affinity_domain>(),
              sycl::info::partition_affinity_domain::not_applicable);
    try
    {
        static_cast<void>(cpu.get_info<question::parent_device>());
        FAIL() << "a device without a parent named one";
    }
    catch (const sycl::exception& error)
    {
        EXPECT_EQ(error.code(), sycl::errc::invalid);
    }
}
