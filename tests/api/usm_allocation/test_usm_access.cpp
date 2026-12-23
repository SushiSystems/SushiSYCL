/**************************************************************************/
/* test_usm_access.cpp                                                    */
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
 * @file test_usm_access.cpp
 * @brief Tests what the library knows of the memory it handed out.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/usm_access.hpp>

#include <gtest/gtest.h>

#include <cstddef>

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Medium_UsmAccess, FindsTheAllocationAPointerPointsInto)
{
    DeviceHandle device = nullptr;
    ASSERT_EQ(find_default_device(device), Status::Ok);
    void* pointer = nullptr;
    ASSERT_EQ(allocate_usm(device, AllocationKind::Shared, 256, 0, pointer), Status::Ok);
    bool is_found = false;
    AllocationKind kind = AllocationKind::Device;
    EXPECT_EQ(find_usm(device, static_cast<std::byte*>(pointer) + 255, is_found, kind), Status::Ok);
    EXPECT_TRUE(is_found);
    EXPECT_EQ(kind, AllocationKind::Shared);
    EXPECT_EQ(free_usm(device, pointer), Status::Ok);
    EXPECT_EQ(find_usm(device, pointer, is_found, kind), Status::Ok);
    EXPECT_FALSE(is_found);
}
