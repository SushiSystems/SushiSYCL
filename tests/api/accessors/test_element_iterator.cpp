/**************************************************************************/
/* test_element_iterator.cpp                                              */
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
 * @file test_element_iterator.cpp
 * @brief Tests the walk over a block inside a larger one.
 * @author Mustafa Garip
 * @see tests/api/accessors/README.md
 */

#include <SushiSYCL/accessors/element_iterator.hpp>

#include <gtest/gtest.h>

#include <algorithm>
#include <array>
#include <numeric>
#include <type_traits>
#include <vector>

using SushiSYCL::Api::ElementIterator;

static_assert(std::random_access_iterator<ElementIterator<int, 2>>);
static_assert(std::is_trivially_copyable_v<ElementIterator<int, 3>>);
static_assert(std::is_convertible_v<ElementIterator<int, 2>, ElementIterator<const int, 2>>);

/// @brief Has the numbers from 0 to 59 in a block of 3 x 4 x 5.
class Small_ElementIterator : public testing::Test
{
    protected:
        void SetUp() override
        {
            std::iota(numbers.begin(), numbers.end(), 0);
        }

        /// @brief Returns the iterator to the element at @p position of a block of 2 x 2 x 3.
        ElementIterator<int, 3> at(std::size_t position)
        {
            return {numbers.data() + 21, {3, 4, 5}, {2, 2, 3}, position};
        }

        std::array<int, 60> numbers{};
};

TEST_F(Small_ElementIterator, SkipsWhatIsOutsideTheBlock)
{
    const std::vector<int> seen(at(0), at(12));
    EXPECT_EQ(seen, (std::vector<int>{21, 22, 23, 26, 27, 28, 41, 42, 43, 46, 47, 48}));
}

TEST_F(Small_ElementIterator, GoesAnyNumberOfPlaces)
{
    const ElementIterator<int, 3> first = at(0);
    EXPECT_EQ(first[7], 42);
    EXPECT_EQ(*(first + 4), 27);
    EXPECT_EQ(*(4 + first), 27);
    EXPECT_EQ(*(at(12) - 1), 48);
    EXPECT_EQ(at(9) - first, 9);
    EXPECT_TRUE(first < at(1) && at(1) > first && first <= first && first >= first);
}

TEST_F(Small_ElementIterator, LetsAnAlgorithmWriteTheBlock)
{
    std::sort(at(0), at(12),
              [](int left, int right)
              {
                  return left > right;
              });
    EXPECT_EQ(numbers[21], 48);
    EXPECT_EQ(numbers[48], 21);
    EXPECT_EQ(numbers[24], 24);
}
