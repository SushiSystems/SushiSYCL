/**************************************************************************/
/* test_span_reduction.cpp                                                */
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
 * @file test_span_reduction.cpp
 * @brief Tests what `sycl::reduction` makes of a span.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/span_reduction.hpp>

#include <gtest/gtest.h>

#include <array>
#include <type_traits>
#include <utility>

#include <SushiSYCL/group_algorithms/function_objects.hpp>

#include "largest_place.hpp"

using sycl::property::reduction::initialize_to_identity;

namespace
{
    /// @brief Is true when a reduction can be made over a @p Span.
    template <typename Span, typename = void>
    inline constexpr bool is_reduced_v = false;

    /// @brief Asks for a sum.
    template <typename Span>
    inline constexpr bool is_reduced_v<
        Span, std::void_t<decltype(sycl::reduction(std::declval<Span>(), sycl::plus<>()))>> = true;
} // namespace

static_assert(is_reduced_v<sycl::span<int, 4>>);
static_assert(!is_reduced_v<sycl::span<int>>);

TEST(Small_SpanReduction, StartsEachVariableFromTheKnownIdentity)
{
    std::array<int, 3> variables{7, 8, 9};
    const auto term =
        sycl::reduction(sycl::span(variables), sycl::multiplies<>(), initialize_to_identity());
    term.finish(term.start());
    EXPECT_EQ(variables, (std::array<int, 3>{1, 1, 1}));
}

TEST(Small_SpanReduction, KeepsWhatTheVariablesHold)
{
    std::array<int, 2> variables{7, 8};
    const auto term = sycl::reduction(sycl::span(variables), sycl::plus<>());
    term.finish(term.start());
    EXPECT_EQ(variables, (std::array<int, 2>{7, 8}));
}

TEST(Small_SpanReduction, StartsFromTheIdentityTheProgramGives)
{
    std::array<LargestPlace, 2> variables{{{5, 5}, {6, 6}}};
    const auto term = sycl::reduction(sycl::span(variables), LargestPlace{-1000, 0}, KeepLargest(),
                                      initialize_to_identity());
    term.finish(term.start());
    EXPECT_EQ(variables[0].number, -1000);
    EXPECT_EQ(variables[1].number, -1000);
}
