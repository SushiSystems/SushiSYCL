/**************************************************************************/
/* test_array_reduction_term.cpp                                          */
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
 * @file test_array_reduction_term.cpp
 * @brief Tests one reduction over an array of variables.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/array_reduction_term.hpp>

#include <gtest/gtest.h>

#include <type_traits>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>

#include "largest_place.hpp"

using namespace SushiSYCL::Api;

using Sums = ArrayReductionTerm<int, 3, sycl::plus<>, KnownIdentity<int, sycl::plus<>>>;

static_assert(is_reduction_term_v<Sums>);

TEST(Small_ArrayReductionTerm, AddsToTheVariableTheKernelNames)
{
    int variables[] = {100, 200, 300};
    const Sums term(variables, {}, {}, false);
    auto partial = term.start();
    Sums::Reducer sums = term.reducer_over(partial);
    sums[0] += 5;
    ++sums[2];
    sums[2].combine(6).combine(sums.identity());
    term.finish(partial);
    EXPECT_EQ(variables[0], 105);
    EXPECT_EQ(variables[1], 200);
    EXPECT_EQ(variables[2], 307);
}

TEST(Small_ArrayReductionTerm, MergesEachVariableInOrder)
{
    LargestPlace variables[] = {{0, 0}, {9, 9}};
    const ArrayReductionTerm<LargestPlace, 2, KeepLargest, NoIdentity<LargestPlace>> term(
        variables, {}, {}, false);
    auto earlier = term.start();
    auto later = term.start();
    term.reducer_over(earlier)[0].combine({5, 1});
    term.reducer_over(later)[0].combine({5, 2});
    term.merge(earlier, later);
    term.finish(earlier);
    EXPECT_EQ(variables[0].place, 1U);
    EXPECT_EQ(variables[1].place, 9U);
}

TEST(Small_ArrayReductionTerm, TakesAnArrayWithoutVariables)
{
    const ArrayReductionTerm<int, 0, sycl::plus<>, KnownIdentity<int, sycl::plus<>>> term(
        nullptr, {}, {}, true);
    auto total = term.start();
    term.merge(total, term.start());
    term.finish(total);
}
