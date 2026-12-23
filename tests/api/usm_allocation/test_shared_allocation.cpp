/**************************************************************************/
/* test_shared_allocation.cpp                                             */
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
 * @file test_shared_allocation.cpp
 * @brief Tests that each form of the call gives shared memory.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/shared_allocation.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/queues/queue.hpp>

#include "expected_allocation.hpp"

TEST(Medium_SharedAllocation, GivesMemoryOfItsKindInEachForm)
{
    constexpr sycl::usm::alloc K_KIND = sycl::usm::alloc::shared;
    const sycl::queue place;
    expect_allocation(sycl::malloc_shared(100, place.get_device(), place.get_context()), 1, K_KIND,
                      place);
    expect_allocation(sycl::malloc_shared(100, place), 1, K_KIND, place);
    expect_allocation(sycl::malloc_shared<double>(100, place.get_device(), place.get_context()),
                      alignof(double), K_KIND, place);
    expect_allocation(sycl::malloc_shared<double>(100, place), alignof(double), K_KIND, place);
    expect_allocation(
        sycl::aligned_alloc_shared(4096, 100, place.get_device(), place.get_context()), 4096,
        K_KIND, place);
    expect_allocation(sycl::aligned_alloc_shared(4096, 100, place), 4096, K_KIND, place);
    expect_allocation(
        sycl::aligned_alloc_shared<double>(4096, 100, place.get_device(), place.get_context()),
        4096, K_KIND, place);
    expect_allocation(sycl::aligned_alloc_shared<double>(4096, 100, place), 4096, K_KIND, place);
}
