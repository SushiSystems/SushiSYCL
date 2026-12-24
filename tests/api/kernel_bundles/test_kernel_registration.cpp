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

#include <SushiSYCL/kernel_registry/kernel_names.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/runtime_root/process_runtime.hpp>

using SushiSYCL::Status;
using namespace SushiSYCL::Runtime;

TEST(Small_KernelRegistration, ListsTheKernelUntilItEnds)
{
    KernelNames& names = process_runtime().kernel_names();
    KernelSlot slot{"fill", &slot, nullptr, {}};
    {
        const SushiSYCL::Api::KernelRegistration registration(NamedKernel{"Fill", &slot});
        const auto found = names.find("Fill", &slot);
        ASSERT_TRUE(found);
        EXPECT_EQ(found.value()->slot, &slot);
    }
    EXPECT_EQ(names.find("Fill", &slot).status(), Status::Unsupported);
}
