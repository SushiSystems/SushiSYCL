/**************************************************************************/
/* test_matrix_combinations.cpp                                           */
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
 * @file test_matrix_combinations.cpp
 * @brief Tests that a device without matrix units lists no product.
 * @author Mustafa Garip
 * @see tests/extension/matrix/README.md
 */

#include <gtest/gtest.h>

#include <SushiSYCL/matrix/matrix_combinations.hpp>

#include <SushiSYCL/devices/device.hpp>

namespace experimental = sycl::ext::oneapi::experimental;

TEST(Medium_MatrixCombinations, AreNoneOnTheHost)
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    EXPECT_TRUE(cpu.get_info<experimental::info::device::matrix_combinations>().empty());
}
