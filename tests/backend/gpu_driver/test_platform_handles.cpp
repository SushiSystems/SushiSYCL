/**************************************************************************/
/* test_platform_handles.cpp                                              */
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
 * @file test_platform_handles.cpp
 * @brief Tests which handles Vulkan gives out here.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include <gtest/gtest.h>

using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Runtime::counts;

TEST(Small_PlatformHandles, AreOfOnePlatform)
{
    // Files have the number 0 in both enumerations and NT handles the number 1.
    EXPECT_EQ(static_cast<int>(platform_memory_kind()), static_cast<int>(platform_binary_kind()));
}

TEST(Small_PlatformHandles, TellASemaphoreThatCountsFromABinaryOne)
{
    EXPECT_FALSE(counts(platform_binary_kind()));
    EXPECT_TRUE(counts(platform_timeline_kind()));
}
