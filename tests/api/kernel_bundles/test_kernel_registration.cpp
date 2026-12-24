/**************************************************************************/
/* test_kernel_registration.cpp                                           */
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
 * @file test_kernel_registration.cpp
 * @brief Checks that a kernel is listed as long as its registration lives.
 * @author Mustafa Garip
 * @see tests/api/kernel_bundles/README.md
 */

#include <SushiSYCL/kernel_bundles/kernel_registration.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/kernel_bundles/kernel_access.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>

using SushiSYCL::Status;
using namespace SushiSYCL::Api;

TEST(Small_KernelRegistration, ListsTheKernelUntilItEnds)
{
    SushiSYCL::Runtime::KernelSlot slot{"fill", &slot, nullptr, {}};
    KernelReference found = nullptr;
    {
        const KernelRegistration registration({"Fill", &slot});
        ASSERT_EQ(find_kernel("Fill", &slot, found), Status::Ok);
        EXPECT_EQ(found->slot, &slot);
    }
    EXPECT_EQ(find_kernel("Fill", &slot, found), Status::Unsupported);
}
