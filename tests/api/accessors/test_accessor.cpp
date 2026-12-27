/**************************************************************************/
/* test_accessor.cpp                                                      */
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
 * @file test_accessor.cpp
 * @brief Tests accessors on their way into a command.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/accessor.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <type_traits>
#include <vector>

#include <SushiSYCL/queues/queue.hpp>

using sycl::access_mode;
using sycl::accessor;
using sycl::target;

static_assert(std::is_trivially_copyable_v<accessor<int>>);
static_assert(std::is_trivially_copyable_v<accessor<const float, 3>>);
static_assert(std::is_convertible_v<accessor<int>, accessor<const int>>);
static_assert(std::is_convertible_v<accessor<const int>, accessor<int, 1, access_mode::read>>);
static_assert(std::is_convertible_v<accessor<int, 1, access_mode::read>, accessor<const int>>);
static_assert(!std::is_convertible_v<accessor<int, 1, access_mode::write>, accessor<const int>>);
static_assert(!std::is_convertible_v<accessor<const int>, accessor<int>>);
static_assert(std::is_same_v<accessor<const int>::reference, const int&>);
static_assert(std::is_same_v<accessor<int, 1, access_mode::read>::value_type, const int>);

TEST(Small_Accessor, IsAPlaceholderWithoutAHandler)
{
    sycl::buffer<int, 2> buffer(sycl::range<2>(3, 4));
    const accessor all(buffer);
    const accessor row(buffer, sycl::range<2>(1, 4), sycl::id<2>(2, 0), sycl::write_only);
    static_assert(std::is_same_v<decltype(all), const accessor<int, 2>>);
    static_assert(std::is_same_v<decltype(row), const accessor<int, 2, access_mode::write>>);
    EXPECT_TRUE(all.is_placeholder());
    EXPECT_EQ(all.size(), 12U);
    EXPECT_EQ(row.get_range(), sycl::range<2>(1, 4));
    EXPECT_EQ(row.get_offset(), sycl::id<2>(2, 0));
    EXPECT_FALSE((accessor<int, 2>().is_placeholder()));
}

TEST(Small_Accessor, IsEqualToItsCopies)
{
    sycl::buffer<int> buffer(4);
    const accessor first(buffer);
    const accessor copy = first;
    const accessor other(buffer, sycl::range<1>(2));
    const std::hash<accessor<int>> hash;
    EXPECT_TRUE(copy == first);
    EXPECT_TRUE(other != first);
    EXPECT_EQ(hash(copy), hash(first));
}

TEST(Small_Accessor, HasThePropertyItWasMadeWith)
{
    using sycl::property::no_init;
    sycl::buffer<int> buffer(4);
    const accessor made(buffer, sycl::range<1>(2), sycl::no_init);
    const accessor plain(buffer);
    EXPECT_TRUE(made.has_property<no_init>());
    EXPECT_FALSE(made.has_property<sycl::property::buffer::use_host_ptr>());
    EXPECT_FALSE(plain.has_property<no_init>());
    EXPECT_NO_THROW(static_cast<void>(made.get_property<no_init>()));
    EXPECT_THROW(static_cast<void>(plain.get_property<no_init>()), sycl::exception);
}

TEST(Small_Accessor, ExchangesWhatItReaches)
{
    sycl::buffer<int> buffer(4);
    accessor all(buffer);
    accessor<int> nothing;
    all.swap(nothing);
    EXPECT_TRUE(all.empty());
    EXPECT_EQ(nothing.size(), 4U);
}

TEST(Medium_Accessor, FindsTheMemoryOfItsCommand)
{
    std::vector<int> numbers{1, 2, 3, 4};
    sycl::queue queue;
    sycl::buffer buffer(numbers);
    queue.submit(
        [&](sycl::handler& group)
        {
            const accessor all(buffer, group, sycl::read_write);
            const accessor two(buffer, group, sycl::range<1>(2), sycl::id<1>(1), sycl::read_only);
            const accessor<int, 0> one(buffer, group);
            const accessor on_host(buffer, group, sycl::read_only_host_task);
            EXPECT_FALSE(all.is_placeholder());
            EXPECT_EQ(all.get_pointer().get(), numbers.data());
            EXPECT_EQ(two.get_multi_ptr<sycl::access::decorated::no>().get(), numbers.data());
            EXPECT_EQ(&two[0], &numbers[1]);
            static_assert(std::is_same_v<decltype(on_host.get_pointer()), const int*>);
            EXPECT_EQ(on_host.get_pointer(), numbers.data());
            EXPECT_EQ(one.size(), 4U);
        });
}

TEST(Medium_Accessor, RefusesADeviceOutsideTheContextOfItsBuffer)
{
    sycl::queue queue;
    sycl::buffer<int> buffer(
        4, {sycl::property::buffer::context_bound(sycl::context(queue.get_device()))});
    queue.submit(
        [&](sycl::handler& group)
        {
            EXPECT_FALSE(accessor(buffer, group).is_placeholder());
        });
}
