/**************************************************************************/
/* test_usm_pointers.cpp                                                  */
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
 * @file test_usm_pointers.cpp
 * @brief Tests how a program looks a pointer up and frees it.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/usm_pointers.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/usm_allocation/device_allocation.hpp>

TEST(Medium_UsmPointers, NameTheDeviceOfTheirAllocation)
{
    const sycl::queue place;
    int* const pointer = sycl::malloc_device<int>(10, place);
    EXPECT_EQ(sycl::get_pointer_device(pointer + 9, place.get_context()), place.get_device());
    sycl::free(pointer, place);
}

TEST(Medium_UsmPointers, AreUnknownOutsideEveryAllocation)
{
    const sycl::queue place;
    int elsewhere = 0;
    EXPECT_EQ(sycl::get_pointer_type(&elsewhere, place.get_context()), sycl::usm::alloc::unknown);
    EXPECT_THROW(static_cast<void>(sycl::get_pointer_device(&elsewhere, place.get_context())),
                 sycl::exception);
    EXPECT_THROW(sycl::free(&elsewhere, place), sycl::exception);
}

TEST(Medium_UsmPointers, MayBeNullWhenTheyAreFreed)
{
    EXPECT_NO_THROW(sycl::free(nullptr, sycl::queue()));
}
