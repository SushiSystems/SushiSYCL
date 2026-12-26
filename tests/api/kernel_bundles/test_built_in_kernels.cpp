/**************************************************************************/
/* test_built_in_kernels.cpp                                              */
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
 * @file test_built_in_kernels.cpp
 * @brief Tests that a device brings no kernel along.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/built_in_kernels.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/devices/device.hpp>

TEST(Medium_BuiltInKernels, AreNoneOnTheHost)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_TRUE(cpu.get_info<sycl::info::device::built_in_kernel_ids>().empty());
}
