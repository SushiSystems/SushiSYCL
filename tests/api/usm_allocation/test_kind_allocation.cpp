/**************************************************************************/
/* test_kind_allocation.cpp                                               */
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
 * @file test_kind_allocation.cpp
 * @brief Tests that a call that names the kind gives memory of it.
 * @author Mustafa Garip
 * @see tests/api/usm_allocation/README.md
 */

#include <SushiSYCL/usm_allocation/kind_allocation.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/queues/queue.hpp>

#include "expected_allocation.hpp"

TEST(Medium_KindAllocation, GivesMemoryOfTheKindItNamesInEachForm)
{
    const sycl::queue place;
    const sycl::device target = place.get_device();
    const sycl::context owner = place.get_context();
    for (const sycl::usm::alloc kind :
         {sycl::usm::alloc::host, sycl::usm::alloc::device, sycl::usm::alloc::shared})
    {
        expect_allocation(sycl::malloc(100, target, owner, kind), 1, kind, place);
        expect_allocation(sycl::malloc<int>(100, place, kind), alignof(int), kind, place);
        expect_allocation(sycl::aligned_alloc(1024, 100, target, owner, kind), 1024, kind, place);
        expect_allocation(sycl::aligned_alloc<int>(1024, 100, place, kind), 1024, kind, place);
    }
}
