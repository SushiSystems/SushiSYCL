/**************************************************************************/
/* test_accessed_elements.cpp                                             */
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
 * @file test_accessed_elements.cpp
 * @brief Tests how an accessor reaches the elements of a buffer.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/accessed_elements.hpp>

#include <gtest/gtest.h>

#include <array>
#include <numeric>
#include <type_traits>
#include <vector>

using SushiSYCL::Api::AccessedElements;

namespace
{
    /// @brief Lets a test make what accessors inherit.
    template <typename Element, int Dimensions>
    class TestElements : public AccessedElements<Element, Dimensions>
    {
            using Base = AccessedElements<Element, Dimensions>;

        public:
            TestElements() = default;

            /// @brief Reaches the @p shape elements from @p offset on of @p extent ones at @p data.
            TestElements(Element* data, const typename Base::Extent& extent,
                         const typename Base::Extent& shape, const typename Base::Place& offset)
                : Base(data, extent, shape, offset)
            {
            }
    };
} // namespace

static_assert(std::is_trivially_copyable_v<TestElements<int, 3>>);

/// @brief Has the numbers from 0 to 59.
class Small_AccessedElements : public testing::Test
{
    protected:
        void SetUp() override
        {
            std::iota(numbers.begin(), numbers.end(), 0);
        }

        std::array<int, 60> numbers{};
};

TEST_F(Small_AccessedElements, CountFromTheirOffset)
{
    const TestElements<int, 3> block(numbers.data(), {3, 4, 5}, {2, 2, 3}, {1, 0, 1});
    EXPECT_EQ(block.size(), 12U);
    EXPECT_EQ(block.byte_size(), 12 * sizeof(int));
    EXPECT_EQ(block.get_range(), sycl::range<3>(2, 2, 3));
    EXPECT_EQ(block.get_offset(), sycl::id<3>(1, 0, 1));
    EXPECT_EQ((block[{1, 1, 2}]), 48);
    EXPECT_EQ(block[1][1][2], 48);
    EXPECT_EQ(block[sycl::id<3>(0, 1, 0)], 26);
}

TEST_F(Small_AccessedElements, AreWalkedInBothDirections)
{
    const TestElements<int, 2> block(numbers.data(), {6, 10}, {2, 2}, {1, 3});
    const TestElements<int, 1> row(numbers.data(), {60}, {3}, {7});
    EXPECT_EQ(std::vector<int>(block.begin(), block.end()), (std::vector<int>{13, 14, 23, 24}));
    EXPECT_EQ(std::vector<int>(block.rbegin(), block.rend()), (std::vector<int>{24, 23, 14, 13}));
    EXPECT_EQ(std::vector<int>(row.cbegin(), row.cend()), (std::vector<int>{7, 8, 9}));
    EXPECT_EQ(*row.crbegin(), 9);
    static_assert(std::is_same_v<decltype(row.begin()), int*>);
    static_assert(std::is_same_v<decltype(row.cbegin()), const int*>);
}

TEST_F(Small_AccessedElements, ReachTheOneElementWithoutDimensions)
{
    const TestElements<int, 0> one(numbers.data() + 5, {1}, {1}, {});
    const int number = one;
    EXPECT_EQ(number, 5);
    EXPECT_EQ(one.size(), 1U);
}

TEST_F(Small_AccessedElements, ReachNothingAtFirst)
{
    const TestElements<int, 2> nothing;
    EXPECT_TRUE(nothing.empty());
    EXPECT_EQ(nothing.begin(), nothing.end());
    EXPECT_GT(nothing.max_size(), 1U << 20U);
}
