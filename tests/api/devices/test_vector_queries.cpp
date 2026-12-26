/**************************************************************************/
/* test_vector_queries.cpp                                                */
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
 * @file test_vector_queries.cpp
 * @brief Tests that the widths of a vector follow from the size of its elements.
 * @author Mustafa Garip
 * @see tests/api/devices/README.md
 */

#include <SushiSYCL/devices/vector_queries.hpp>

#include <gtest/gtest.h>

#include <cstddef>

#include <SushiSYCL/devices/device.hpp>

namespace question = sycl::info::device;

TEST(Medium_VectorQueries, HoldTheSameBytesOfEveryType)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    const std::size_t bytes = cpu.get_info<question::native_vector_width_char>();
    EXPECT_GE(bytes, 16U);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_short>() * sizeof(short), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_int>() * sizeof(int), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_long>() * sizeof(long), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_long_long>() * sizeof(long long), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_float>() * sizeof(float), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_double>() * sizeof(double), bytes);
    EXPECT_EQ(cpu.get_info<question::native_vector_width_half>() * 2, bytes);
}

TEST(Medium_VectorQueries, PreferTheWidthTheDeviceHas)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_char>(),
              cpu.get_info<question::native_vector_width_char>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_short>(),
              cpu.get_info<question::native_vector_width_short>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_int>(),
              cpu.get_info<question::native_vector_width_int>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_long>(),
              cpu.get_info<question::native_vector_width_long>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_long_long>(),
              cpu.get_info<question::native_vector_width_long_long>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_float>(),
              cpu.get_info<question::native_vector_width_float>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_double>(),
              cpu.get_info<question::native_vector_width_double>());
    EXPECT_EQ(cpu.get_info<question::preferred_vector_width_half>(),
              cpu.get_info<question::native_vector_width_half>());
}
