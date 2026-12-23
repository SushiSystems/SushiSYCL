/**************************************************************************/
/* test_atomic_number.cpp                                                 */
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
 * @file test_atomic_number.cpp
 * @brief Tests the arithmetic of atomic numbers.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#include <SushiSYCL/atomics/atomic_number.hpp>

#include <gtest/gtest.h>

#include <limits>

#include "plain_atomic.hpp"

namespace
{
    /// @brief Runs a test for a number of each kind.
    template <typename Value>
    class Small_AtomicNumber : public ::testing::Test
    {
    };

    using Numbers = ::testing::Types<int, unsigned int, long, unsigned long long, float, double>;
} // namespace

TYPED_TEST_SUITE(Small_AtomicNumber, Numbers);

TYPED_TEST(Small_AtomicNumber, GrowsAndShrinks)
{
    TypeParam object = 10;
    const PlainAtomic<TypeParam> atomic(object);
    EXPECT_EQ(atomic.fetch_add(5), TypeParam(10));
    EXPECT_EQ(atomic.fetch_sub(3), TypeParam(15));
    EXPECT_EQ(atomic += 8, TypeParam(20));
    EXPECT_EQ(atomic -= 13, TypeParam(7));
    EXPECT_EQ(object, TypeParam(7));
}

TYPED_TEST(Small_AtomicNumber, KeepsTheSmallerOrTheLarger)
{
    TypeParam object = 10;
    const PlainAtomic<TypeParam> atomic(object);
    EXPECT_EQ(atomic.fetch_min(12), TypeParam(10));
    EXPECT_EQ(atomic.fetch_min(4), TypeParam(10));
    EXPECT_EQ(atomic.fetch_max(3), TypeParam(4));
    EXPECT_EQ(atomic.fetch_max(6), TypeParam(4));
    EXPECT_EQ(object, TypeParam(6));
}

TEST(Small_AtomicSum, WrapsAroundInAnInteger)
{
    int object = std::numeric_limits<int>::max();
    const PlainAtomic<int> atomic(object);
    EXPECT_EQ(atomic += 1, std::numeric_limits<int>::min());
    EXPECT_EQ(atomic -= std::numeric_limits<int>::min(), 0);
}
