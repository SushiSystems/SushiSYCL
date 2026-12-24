/**************************************************************************/
/* test_launch_argument.cpp                                               */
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
 * @file test_launch_argument.cpp
 * @brief Tests how a launch describes the object of its kernel.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/launch_argument.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>

#include "fake_vendor.hpp"

using namespace SushiSYCL::CudaInterface;

TEST(Small_LaunchArgument, NamesTheBytesTheirNumberAndTheEnd)
{
    const std::array<std::byte, 3> object{};
    LaunchArgument argument(launch_over(object.data(), object.size()), 9);
    void** const extra = argument.extra();

    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(extra[0]), K_LAUNCH_BUFFER);
    EXPECT_EQ(extra[1], object.data());
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(extra[2]), K_LAUNCH_SIZE);
    EXPECT_EQ(*static_cast<const std::size_t*>(extra[3]), object.size());
    EXPECT_EQ(reinterpret_cast<std::uintptr_t>(extra[4]), 9U);
}
