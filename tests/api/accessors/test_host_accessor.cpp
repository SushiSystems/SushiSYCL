/**************************************************************************/
/* test_host_accessor.cpp                                                 */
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
 * @file test_host_accessor.cpp
 * @brief Tests how the host reaches the elements of a buffer.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/host_accessor.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <numeric>
#include <thread>
#include <type_traits>
#include <vector>

using sycl::access_mode;
using sycl::host_accessor;

static_assert(std::is_convertible_v<host_accessor<int>, host_accessor<const int>>);
static_assert(
    std::is_convertible_v<host_accessor<const int>, host_accessor<int, 1, access_mode::read>>);
static_assert(!std::is_convertible_v<host_accessor<const int>, host_accessor<int>>);

/// @brief Has a buffer of 3 x 4 numbers from 0 to 11.
class Small_HostAccessor : public testing::Test
{
    protected:
        std::vector<int> numbers = []
        {
            std::vector<int> list(12);
            std::iota(list.begin(), list.end(), 0);
            return list;
        }();
        sycl::buffer<int, 2> buffer{numbers.data(), sycl::range<2>(3, 4)};
};

TEST_F(Small_HostAccessor, ReachesABlock)
{
    const host_accessor block(buffer, sycl::range<2>(2, 2), sycl::id<2>(1, 1), sycl::read_only);
    static_assert(std::is_same_v<decltype(block), const host_accessor<int, 2, access_mode::read>>);
    EXPECT_EQ(std::vector<int>(block.begin(), block.end()), (std::vector<int>{5, 6, 9, 10}));
    EXPECT_EQ(block[1][0], 9);
    EXPECT_EQ(block.get_pointer(), numbers.data());
}

TEST_F(Small_HostAccessor, WritesTheElements)
{
    const host_accessor held(buffer);
    held[2][3] = 70;
    held[{0, 1}] = 80;
    EXPECT_EQ((host_accessor<const int, 2>(held)[2][3]), 70);
    EXPECT_EQ(numbers[1], 80);
}

TEST_F(Small_HostAccessor, WritesTheOneElement)
{
    sycl::buffer<int> single(1);
    const host_accessor<int, 0> one(single);
    one = 5;
    const int number = one;
    EXPECT_EQ(number, 5);
}

TEST_F(Small_HostAccessor, HasThePropertyItWasMadeWith)
{
    using sycl::property::no_init;
    const host_accessor made(buffer, sycl::write_only, sycl::no_init);
    const host_accessor plain(buffer);
    EXPECT_TRUE(made.has_property<no_init>());
    EXPECT_FALSE(plain.has_property<no_init>());
    EXPECT_NO_THROW(static_cast<void>(made.get_property<no_init>()));
    EXPECT_THROW(static_cast<void>(plain.get_property<no_init>()), sycl::exception);
}

TEST_F(Small_HostAccessor, IsTheSameAsItsCopies)
{
    host_accessor held(buffer);
    const host_accessor copy = held;
    const host_accessor other(buffer);
    const std::hash<host_accessor<int, 2>> hash;
    EXPECT_TRUE(copy == held);
    EXPECT_TRUE(other != held);
    EXPECT_EQ(hash(copy), hash(held));
    host_accessor<int, 2> nothing;
    held.swap(nothing);
    EXPECT_TRUE(held.empty());
    EXPECT_TRUE(copy == nothing);
}

TEST_F(Small_HostAccessor, HasNoOffsetWithoutElements)
{
    EXPECT_EQ((host_accessor<int, 2>().get_offset()), sycl::id<2>(0, 0));
    EXPECT_EQ((host_accessor<int, 3>().get_offset()), sycl::id<3>(0, 0, 0));
}

TEST_F(Small_HostAccessor, RefusesElementsTheBufferLacks)
{
    EXPECT_THROW(host_accessor(buffer, sycl::range<2>(3, 4), sycl::id<2>(0, 1)), sycl::exception);
    EXPECT_THROW(host_accessor(buffer, sycl::read_only, {sycl::no_init}), sycl::exception);
}
