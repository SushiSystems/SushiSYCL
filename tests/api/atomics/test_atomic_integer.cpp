/**************************************************************************/
/* test_atomic_integer.cpp                                                */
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
 * @file test_atomic_integer.cpp
 * @brief Tests the counting and the bits of atomic integers.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#include <SushiSYCL/atomics/atomic_integer.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include "plain_atomic.hpp"

TEST(Small_AtomicInteger, CountsUpAndDown)
{
    std::int64_t object = 5;
    const PlainAtomic<std::int64_t> atomic(object);
    EXPECT_EQ(++atomic, 6);
    EXPECT_EQ(atomic++, 6);
    EXPECT_EQ(--atomic, 6);
    EXPECT_EQ(atomic--, 6);
    EXPECT_EQ(object, 5);
}

TEST(Small_AtomicInteger, CombinesItsBits)
{
    std::uint32_t object = 0b1100;
    const PlainAtomic<std::uint32_t> atomic(object);
    EXPECT_EQ(atomic.fetch_and(0b0110), 0b1100U);
    EXPECT_EQ(atomic.fetch_or(0b0001), 0b0100U);
    EXPECT_EQ(atomic.fetch_xor(0b1111), 0b0101U);
    EXPECT_EQ(object, 0b1010U);
    EXPECT_EQ(atomic &= 0b0011, 0b0010U);
    EXPECT_EQ(atomic |= 0b1000, 0b1010U);
    EXPECT_EQ(atomic ^= 0b0010, 0b1000U);
}
