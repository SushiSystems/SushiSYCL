/**************************************************************************/
/* test_requested_launch.cpp                                              */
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
 * @file test_requested_launch.cpp
 * @brief Tests that a backend is told everything a program says about a launch.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/requested_launch.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstdint>

using SushiSYCL::Api::kernel_launch_of;

TEST(Small_RequestedLaunch, KeepsTheSizesAndTheArgument)
{
    std::uint64_t argument = 5;
    int kernel = 0;
    SushiSYCL::LaunchRequest request;
    request.argument = &argument;
    request.argument_size = sizeof argument;
    request.argument_alignment = alignof(std::uint64_t);
    request.global_size = {{8, 6, 4}};
    request.local_size = {{4, 3, 2}};
    request.dynamic_local_size = 128;

    const auto launch = kernel_launch_of(request, &kernel);
    EXPECT_EQ(launch.kernel, &kernel);
    EXPECT_EQ(launch.argument, &argument);
    EXPECT_EQ(launch.argument_size, sizeof argument);
    EXPECT_EQ(launch.argument_alignment, alignof(std::uint64_t));
    EXPECT_EQ(launch.global_range, (std::array<std::size_t, 3>{8, 6, 4}));
    EXPECT_EQ(launch.local_range, (std::array<std::size_t, 3>{4, 3, 2}));
    EXPECT_EQ(launch.dynamic_local_size, 128U);
}
