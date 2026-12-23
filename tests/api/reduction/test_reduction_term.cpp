/**************************************************************************/
/* test_reduction_term.cpp                                                */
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
 * @file test_reduction_term.cpp
 * @brief Tests one reduction and the operators of its reducer.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/reduction_term.hpp>

#include <gtest/gtest.h>

#include <functional>
#include <type_traits>
#include <utility>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>

#include "largest_place.hpp"

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Returns 6 combined with what @p add gives a reducer of @p Operator.
    template <typename Operator, typename Add>
    int reduced(const Add& add)
    {
        int variable = 6;
        const ReductionTerm<int, Operator, KnownIdentity<int, Operator>> term(&variable, {}, {},
                                                                              false);
        auto partial = term.start();
        typename std::remove_const_t<decltype(term)>::Reducer reducer = term.reducer_over(partial);
        add(reducer);
        term.finish(partial);
        return variable;
    }

    /// @brief Is true when a `Reducer&` can be added to.
    template <typename Reducer, typename = void>
    inline constexpr bool has_plus_v = false;

    /// @brief Asks for `reducer += 1`.
    template <typename Reducer>
    inline constexpr bool
        has_plus_v<Reducer, std::void_t<decltype(std::declval<Reducer&>() += 1)>> = true;
} // namespace

static_assert(has_plus_v<sycl::reducer<int, sycl::plus<int>, 0, NoIdentity<int>>>);
static_assert(!has_plus_v<sycl::reducer<int, sycl::plus<long>, 0, NoIdentity<int>>>);
static_assert(!has_plus_v<sycl::reducer<int, sycl::multiplies<>, 0, NoIdentity<int>>>);
static_assert(!std::is_move_constructible_v<sycl::reducer<int, sycl::plus<>, 0, NoIdentity<int>>>);

TEST(Small_Reducer, CombinesThroughTheOperatorOfItsReduction)
{
    EXPECT_EQ(reduced<sycl::plus<>>(
                  [](auto& sum)
                  {
                      ++(sum += 4);
                  }),
              11);
    EXPECT_EQ(reduced<sycl::multiplies<>>(
                  [](auto& product)
                  {
                      product *= 7;
                  }),
              42);
    EXPECT_EQ(reduced<sycl::bit_and<>>(
                  [](auto& bits)
                  {
                      bits &= 12;
                  }),
              4);
    EXPECT_EQ(reduced<sycl::bit_or<>>(
                  [](auto& bits)
                  {
                      bits |= 9;
                  }),
              15);
    EXPECT_EQ(reduced<sycl::bit_xor<>>(
                  [](auto& bits)
                  {
                      bits ^= 5;
                  }),
              3);
    EXPECT_EQ(reduced<sycl::maximum<>>(
                  [](auto& most)
                  {
                      most.combine(3).combine(8);
                  }),
              8);
}

TEST(Small_Reducer, NamesTheIdentity)
{
    EXPECT_EQ(reduced<sycl::plus<int>>(
                  [](auto& sum)
                  {
                      sum += sum.identity() + 1;
                  }),
              7);
}

TEST(Small_ReductionTerm, MergesInOrder)
{
    LargestPlace variable{0, 0};
    const ReductionTerm<LargestPlace, KeepLargest, NoIdentity<LargestPlace>> term(&variable, {}, {},
                                                                                  false);
    auto earlier = term.start();
    auto later = term.start();
    term.reducer_over(earlier).combine({5, 1});
    term.reducer_over(later).combine({5, 2});
    term.merge(earlier, later);
    term.finish(earlier);
    EXPECT_EQ(variable.place, 1U);
}
