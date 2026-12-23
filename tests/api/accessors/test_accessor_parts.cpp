/**************************************************************************/
/* test_accessor_parts.cpp                                                */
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
 * @file test_accessor_parts.cpp
 * @brief Tests what a command reads from an accessor.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/accessor_parts.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/queues/queue.hpp>

using SushiSYCL::Api::AccessList;
using SushiSYCL::Api::AccessorParts;
using SushiSYCL::Api::is_accessor_v;

static_assert(is_accessor_v<sycl::accessor<int, 2>>);
static_assert(!is_accessor_v<int*>);

TEST(Medium_AccessorParts, NameThePlaceOfAPlaceholderOnceItIsRequired)
{
    std::vector<int> numbers(12);
    sycl::queue queue;
    sycl::buffer<int, 2> buffer(numbers.data(), sycl::range<2>(3, 4));
    const sycl::accessor row(buffer, sycl::range<2>(1, 2), sycl::id<2>(1, 1), sycl::read_only);
    queue.submit(
        [&](sycl::handler& group)
        {
            AccessList& list = group;
            EXPECT_THROW(static_cast<void>(AccessorParts::data_in(list, row)), sycl::exception);
            AccessorParts::require(list, row);
            ASSERT_EQ(list.accesses().size(), 1U);
            EXPECT_FALSE(list.accesses()[0].writes);
            EXPECT_EQ(AccessorParts::data_in(list, row), numbers.data());
            EXPECT_EQ(AccessorParts::first_in(list, row), numbers.data() + 5);
        });
    EXPECT_EQ(AccessorParts::extent_of(row), sycl::range<2>(3, 4));
    EXPECT_EQ(AccessorParts::shape_of(row), sycl::range<2>(1, 2));
}

TEST(Medium_AccessorParts, RequireAnAccessorOfTheHandlerOnce)
{
    sycl::queue queue;
    sycl::buffer<int> buffer(4);
    queue.submit(
        [&](sycl::handler& group)
        {
            AccessList& list = group;
            AccessorParts::require(list, sycl::accessor(buffer, group));
            EXPECT_EQ(list.accesses().size(), 1U);
        });
}
