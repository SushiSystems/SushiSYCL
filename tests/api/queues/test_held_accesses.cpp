/**************************************************************************/
/* test_held_accesses.cpp                                                 */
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
 * @file test_held_accesses.cpp
 * @brief Tests that a command is ordered by its accessors as long as it is given.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/held_accesses.hpp>

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>
#include <SushiSYCL/queues/queue.hpp>

TEST(Medium_HeldAccesses, LetTheHostWaitForTheCommand)
{
    std::vector<int> numbers(1000);
    sycl::queue queue;
    sycl::buffer buffer(numbers);
    queue.submit(
        [&](sycl::handler& group)
        {
            group.fill(sycl::accessor(buffer, group, sycl::write_only), 7);
        });
    EXPECT_EQ(sycl::host_accessor(buffer, sycl::read_only)[999], 7);
}

TEST(Medium_HeldAccesses, LetGoOfTheBuffersOfACommandThatWasNotGiven)
{
    sycl::queue queue;
    sycl::buffer<int> buffer(4);
    const auto fail = [&](sycl::handler& group)
    {
        const sycl::accessor held(buffer, group);
        throw std::runtime_error("the group has changed its mind");
    };
    EXPECT_THROW(queue.submit(fail), std::runtime_error);
    EXPECT_EQ(sycl::host_accessor(buffer, sycl::write_only).size(), 4U);
}
