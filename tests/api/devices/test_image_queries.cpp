/**************************************************************************/
/* test_image_queries.cpp                                                 */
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
 * @file test_image_queries.cpp
 * @brief Tests that a device without images has no room for one.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/image_queries.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/devices/device.hpp>

#include "host_device.hpp"

namespace question = sycl::info::device;

TEST(Medium_ImageQueries, TellThatNoImageFitsWithoutTheAspect)
{
    const sycl::device cpu = host_device();
    ASSERT_FALSE(cpu.has(sycl::aspect::image));
    EXPECT_EQ(cpu.get_info<question::max_read_image_args>(), 0U);
    EXPECT_EQ(cpu.get_info<question::max_write_image_args>(), 0U);
    EXPECT_EQ(cpu.get_info<question::max_samplers>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image2d_max_width>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image2d_max_height>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image3d_max_width>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image3d_max_height>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image3d_max_depth>(), 0U);
    EXPECT_EQ(cpu.get_info<question::image_max_buffer_size>(), 0U);
}
