/**************************************************************************/
/* test_buffer_plan.cpp                                                   */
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
 * @file test_buffer_plan.cpp
 * @brief Tests what a new buffer begins with.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer_plan.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <vector>

#include "counting_allocator.hpp"

using namespace SushiSYCL::Api;

/// @brief Has an allocator that counts and plans for 3 numbers.
class Small_BufferPlan : public testing::Test
{
    protected:
        AllocationCounts counts;
        CountingAllocator<int> allocator{counts};
        sycl::property_list properties;
        BufferPlan<int, CountingAllocator<int>> plan{3, allocator, properties};
};

TEST_F(Small_BufferPlan, AllocatesNothingBeforeTheFirstUse)
{
    const auto part = plan.make();
    EXPECT_EQ(part->size(), 3 * sizeof(int));
    EXPECT_EQ(counts.allocated, 0U);
}

TEST_F(Small_BufferPlan, UsesTheMemoryOfTheProgram)
{
    std::vector<int> numbers(3);
    static_cast<void>(plan.make_over(numbers.data()));
    static_cast<void>(plan.make_over(static_cast<const int*>(numbers.data())));
    EXPECT_EQ(counts.allocated, 0U);
}

TEST_F(Small_BufferPlan, SharesTheMemoryOfASharedPointer)
{
    const std::shared_ptr<int[]> numbers(new int[3]{});
    {
        const auto part = plan.make_over(numbers);
        EXPECT_EQ(numbers.use_count(), 2);
    }
    EXPECT_EQ(numbers.use_count(), 1);
}

TEST_F(Small_BufferPlan, CopiesTheElementsBehindAnIterator)
{
    const std::vector<int> numbers(3);
    static_cast<void>(plan.make_from(numbers.begin()));
    EXPECT_EQ(counts.allocated, 3U);
    EXPECT_EQ(counts.freed, 3U);
}
