/**************************************************************************/
/* test_span.cpp                                                          */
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
 * @file test_span.cpp
 * @brief Tests what `sycl::span` shows, which spans turn into each other and the parts of one.
 * @author Mustafa Garip
 * @see tests/api/span/README.md
 */

#include <SushiSYCL/span/span.hpp>

#include <array>
#include <cstddef>
#include <span>
#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/device_copyable/is_device_copyable.hpp>

#include <gtest/gtest.h>

using sycl::dynamic_extent;
using sycl::span;

static_assert(sizeof(span<int, 4>) == sizeof(int*));
static_assert(std::is_trivially_copyable_v<span<int>>);
static_assert(sycl::is_device_copyable_v<span<int>> && sycl::is_device_copyable_v<span<int, 4>>);
static_assert(std::is_same_v<span<const int>::value_type, int>);

static_assert(std::is_default_constructible_v<span<int>>);
static_assert(std::is_default_constructible_v<span<int, 0>>);
static_assert(!std::is_default_constructible_v<span<int, 4>>);

static_assert(std::is_convertible_v<span<int, 4>, span<int>>);
static_assert(std::is_convertible_v<span<int, 4>, span<const int, 4>>);
static_assert(!std::is_convertible_v<span<int>, span<int, 4>>);
static_assert(std::is_constructible_v<span<int, 4>, span<int>>);
static_assert(!std::is_constructible_v<span<int, 4>, span<int, 3>>);
static_assert(!std::is_constructible_v<span<int>, span<const int>>);

static_assert(std::is_convertible_v<std::span<int>&, span<int>>);
static_assert(std::is_convertible_v<span<int>&, std::span<int>>);
static_assert(!std::is_same_v<span<int>, std::span<int>>);

static_assert(std::is_convertible_v<std::vector<int>&, span<int>>);
static_assert(!std::is_convertible_v<std::vector<int>&, span<int, 4>>);
static_assert(!std::is_constructible_v<span<int>, std::vector<int>>);
static_assert(!std::is_constructible_v<span<int, 4>, int (&)[3]>);

namespace
{
    constexpr std::array<int, 5> K_NUMBERS{10, 11, 12, 13, 14};
} // namespace

static_assert(std::is_same_v<decltype(span(K_NUMBERS)), span<const int, 5>>);
static_assert(std::is_same_v<decltype(span(std::declval<int (&)[3]>())), span<int, 3>>);
static_assert(std::is_same_v<decltype(span(std::declval<int*>(), 3)), span<int>>);
static_assert(std::is_same_v<decltype(span(std::declval<std::vector<int>&>())), span<int>>);
static_assert(
    std::is_same_v<decltype(span(std::declval<const std::vector<int>&>())), span<const int>>);

static_assert(span(K_NUMBERS).size_bytes() == 5 * sizeof(int));
static_assert(span(K_NUMBERS).front() == 10 && span(K_NUMBERS).back() == 14);
static_assert(*span(K_NUMBERS).rbegin() == 14);
static_assert(span<int>().empty() && span<int>().data() == nullptr);

static_assert(std::is_same_v<decltype(span(K_NUMBERS).subspan<2>()), span<const int, 3>>);
static_assert(std::is_same_v<decltype(span(K_NUMBERS).subspan<1, 2>()), span<const int, 2>>);
static_assert(std::is_same_v<decltype(span<int>().subspan<0>()), span<int>>);
static_assert(span(K_NUMBERS).first<2>()[1] == 11);
static_assert(span(K_NUMBERS).last<2>()[0] == 13);
static_assert(span(K_NUMBERS).subspan<2>()[0] == 12);

TEST(Small_Span, WritesToTheElementsItShows)
{
    std::vector<int> numbers(4, 1);
    const span<int> view(numbers);

    for (int& number : view)
    {
        number += 5;
    }
    view[3] = 0;

    EXPECT_EQ(numbers, (std::vector<int>{6, 6, 6, 0}));
}

TEST(Small_Span, GivesPartsOfASizeKnownAtRunTime)
{
    std::vector<int> numbers{0, 1, 2, 3, 4, 5};
    const span<int> view(numbers.data(), numbers.data() + numbers.size());

    EXPECT_EQ(view.first(2).back(), 1);
    EXPECT_EQ(view.last(2).front(), 4);
    EXPECT_EQ(view.subspan(1, 3).size(), 3U);
    EXPECT_EQ(view.subspan(4).size(), 2U);
    EXPECT_EQ(view.subspan(4).front(), 4);
}
