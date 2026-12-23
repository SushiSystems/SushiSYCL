/**************************************************************************/
/* test_partial_value.cpp                                                 */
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
 * @file test_partial_value.cpp
 * @brief Tests what some work-items have combined so far.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/partial_value.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <type_traits>

#include "largest_place.hpp"

using SushiSYCL::Api::OptionalPartial;
using SushiSYCL::Api::SeededPartial;

static_assert(std::is_trivially_copyable_v<SeededPartial<LargestPlace>>);
static_assert(std::is_trivially_copyable_v<OptionalPartial<LargestPlace>>);

TEST(Small_SeededPartial, StartsAtTheIdentityAndMerges)
{
    SeededPartial<int> earlier(0);
    SeededPartial<int> later(0);
    earlier.add(std::plus<>(), 3);
    later.add(std::plus<>(), 4);
    earlier.merge(std::plus<>(), later);
    int variable = 100;
    earlier.finish(std::plus<>(), variable, false);
    EXPECT_EQ(variable, 107);
    earlier.finish(std::plus<>(), variable, true);
    EXPECT_EQ(variable, 7);
}

TEST(Small_OptionalPartial, LeavesTheVariableAloneWithoutAValue)
{
    OptionalPartial<LargestPlace> nothing;
    nothing.merge(KeepLargest(), OptionalPartial<LargestPlace>());
    LargestPlace variable{-5, 7};
    nothing.finish(KeepLargest(), variable, false);
    EXPECT_EQ(variable.number, -5);
    EXPECT_EQ(variable.place, 7U);
}

TEST(Small_OptionalPartial, TakesTheFirstValueAsItIs)
{
    OptionalPartial<LargestPlace> total;
    OptionalPartial<LargestPlace> later;
    later.add(KeepLargest(), {-3, 1});
    later.add(KeepLargest(), {-2, 2});
    total.merge(KeepLargest(), later);
    LargestPlace variable{-5, 7};
    total.finish(KeepLargest(), variable, false);
    EXPECT_EQ(variable.number, -2);
    EXPECT_EQ(variable.place, 2U);
}
