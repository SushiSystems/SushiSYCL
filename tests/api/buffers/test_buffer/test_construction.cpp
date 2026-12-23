/**************************************************************************/
/* test_construction.cpp                                                  */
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
 * @file test_construction.cpp
 * @brief Tests what a buffer holds from the start.
 * @author Mustafa Garip
 * @see tests/api/buffers/README.md
 */

#include <SushiSYCL/buffers/buffer.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <list>
#include <memory>
#include <sstream>
#include <type_traits>
#include <vector>

#include <SushiSYCL/accessors/host_accessor.hpp>

#include "../counting_allocator.hpp"

namespace
{
    /// @brief Returns the elements of @p buffer.
    template <typename T, int Dimensions, typename Allocator>
    std::vector<std::remove_const_t<T>> elements_of(sycl::buffer<T, Dimensions, Allocator>& buffer)
    {
        const sycl::host_accessor held(buffer, sycl::read_only);
        return {held.begin(), held.end()};
    }

    using Numbers = std::vector<int>;
} // namespace

TEST(Small_Buffer, HasASize)
{
    const sycl::buffer<float, 3> buffer(sycl::range<3>(2, 3, 4));
    EXPECT_EQ(buffer.get_range(), sycl::range<3>(2, 3, 4));
    EXPECT_EQ(buffer.size(), 24U);
    EXPECT_EQ(buffer.byte_size(), 96U);
    EXPECT_FALSE(buffer.is_sub_buffer());
}

TEST(Small_Buffer, HoldsTheElementsOfTheProgram)
{
    Numbers numbers{1, 2, 3};
    const Numbers constant{4, 5};
    std::array<int, 2> small{6, 7};
    sycl::buffer from_container(numbers);
    sycl::buffer from_constant(constant);
    sycl::buffer from_array(small);
    sycl::buffer from_pointer(numbers.data(), sycl::range<1>(2));
    static_assert(std::is_same_v<decltype(from_constant), sycl::buffer<int, 1>>);
    EXPECT_EQ(elements_of(from_container), numbers);
    EXPECT_EQ(elements_of(from_constant), constant);
    EXPECT_EQ(elements_of(from_array), (Numbers{6, 7}));
    EXPECT_EQ(elements_of(from_pointer), (Numbers{1, 2}));
}

TEST(Small_Buffer, HoldsConstantElements)
{
    const Numbers constant{4, 5};
    sycl::buffer<const int> buffer(constant.data(), 2);
    EXPECT_EQ(elements_of(buffer), constant);
}

TEST(Small_Buffer, CopiesTheElementsBehindIterators)
{
    std::list<int> numbers{1, 2, 3};
    std::istringstream text("4 5 6 7");
    sycl::buffer from_list(numbers.begin(), numbers.end());
    sycl::buffer from_text{std::istream_iterator<int>(text), std::istream_iterator<int>()};
    numbers.front() = 9;
    EXPECT_EQ(elements_of(from_list), (Numbers{1, 2, 3}));
    EXPECT_EQ(elements_of(from_text), (Numbers{4, 5, 6, 7}));
}

TEST(Small_Buffer, AllocatesWithTheAllocatorOfTheProgram)
{
    AllocationCounts counts;
    {
        sycl::buffer<int, 1, CountingAllocator<int>> buffer(sycl::range<1>(5),
                                                            CountingAllocator<int>(counts));
        EXPECT_EQ(buffer.get_allocator(), CountingAllocator<int>(counts));
        EXPECT_EQ(counts.allocated, 0U);
        const sycl::host_accessor held(buffer, sycl::write_only);
        EXPECT_EQ(counts.allocated, 5U);
    }
    EXPECT_EQ(counts.freed, 5U);
}

TEST(Small_Buffer, LeavesConstantElementsAlone)
{
    const Numbers constant{4, 5};
    {
        sycl::buffer buffer(constant);
        sycl::host_accessor held(buffer);
        EXPECT_NE(held.get_pointer(), constant.data());
        held[0] = 9;
    }
    EXPECT_EQ(constant[0], 4);
}

TEST(Small_Buffer, UsesTheMemoryItIsToldToUse)
{
    const Numbers constant{4, 5};
    sycl::buffer buffer(constant, {sycl::property::buffer::use_host_ptr()});
    const sycl::host_accessor held(buffer, sycl::read_only);
    EXPECT_EQ(held.get_pointer(), constant.data());
}

TEST(Small_Buffer, SharesElementsWithTheProgram)
{
    const std::shared_ptr<int[]> numbers(new int[2]{1, 2});
    const auto number = std::make_shared<int>(3);
    {
        sycl::buffer<int> two(numbers, sycl::range<1>(2));
        sycl::buffer<int> one(number, sycl::range<1>(1));
        sycl::host_accessor{two}[1] = 8;
        sycl::host_accessor{one}[0] = 9;
        EXPECT_EQ(numbers.use_count(), 2);
    }
    EXPECT_EQ(numbers[1], 8);
    EXPECT_EQ(*number, 9);
    EXPECT_EQ(numbers.use_count(), 1);
}

TEST(Small_Buffer, MayBeEmpty)
{
    Numbers nothing;
    sycl::buffer buffer(nothing);
    EXPECT_EQ(buffer.size(), 0U);
    EXPECT_TRUE(elements_of(buffer).empty());
}

TEST(Small_Buffer, IsTheSameAsItsCopies)
{
    const sycl::buffer<int> buffer(4);
    const sycl::buffer<int> copy = buffer;
    const sycl::buffer<int> other(4);
    const std::hash<sycl::buffer<int>> hash;
    EXPECT_TRUE(copy == buffer);
    EXPECT_TRUE(other != buffer);
    EXPECT_EQ(hash(copy), hash(buffer));
    EXPECT_NE(hash(other), hash(buffer));
}

TEST(Small_Buffer, TellsItsProperties)
{
    using sycl::property::buffer::use_host_ptr;
    const sycl::buffer<int> plain(4);
    const sycl::buffer<int> special(4, {use_host_ptr()});
    EXPECT_FALSE(plain.has_property<use_host_ptr>());
    EXPECT_TRUE(special.has_property<use_host_ptr>());
    static_cast<void>(special.get_property<use_host_ptr>());
    EXPECT_THROW(static_cast<void>(plain.get_property<use_host_ptr>()), sycl::exception);
}
