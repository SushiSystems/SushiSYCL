/**************************************************************************/
/* test_array_partial.cpp                                                 */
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
 * @file test_array_partial.cpp
 * @brief Tests the partial values of an array of variables.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/array_partial.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <type_traits>

#include <SushiSYCL/reduction/partial_value.hpp>

using SushiSYCL::Api::ArrayPartial;
using SushiSYCL::Api::SeededPartial;

static_assert(std::is_trivially_copyable_v<ArrayPartial<SeededPartial<int>, 3>>);
static_assert(sizeof(ArrayPartial<SeededPartial<int>, 3>) == 3 * sizeof(int));

TEST(Small_ArrayPartial, HoldsItsStartInEachPlace)
{
    ArrayPartial<SeededPartial<int>, 3> partial(SeededPartial<int>(1));
    partial.elements()[1].add(std::multiplies<>(), 5);
    int variables[] = {0, 0, 0};
    partial.elements()[0].finish(std::multiplies<>(), variables[0], true);
    partial.elements()[1].finish(std::multiplies<>(), variables[1], true);
    partial.elements()[2].finish(std::multiplies<>(), variables[2], true);
    EXPECT_EQ(variables[0], 1);
    EXPECT_EQ(variables[1], 5);
    EXPECT_EQ(variables[2], 1);
}
