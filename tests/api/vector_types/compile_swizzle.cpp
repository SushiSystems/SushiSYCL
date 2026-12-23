/**************************************************************************/
/* compile_swizzle.cpp                                                    */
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
 * @file compile_swizzle.cpp
 * @brief Checks what may be done with a view.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/swizzle.hpp>

#include <type_traits>
#include <utility>

#include <SushiSYCL/vector_types/vec.hpp>

namespace SwizzleChecks
{
    using sycl::vec;

    using Pair = vec<int, 2>;
    using View = decltype(std::declval<Pair&>().swizzle<1, 0>());
    using ReadOnlyView = decltype(std::declval<const Pair&>().swizzle<1, 0>());
    using RepeatingView = decltype(std::declval<Pair&>().swizzle<1, 1>());

    static_assert(!std::is_default_constructible_v<View> && !std::is_copy_constructible_v<View>);
    static_assert(std::is_convertible_v<View, Pair>);
    static_assert(std::is_assignable_v<View, Pair> && std::is_assignable_v<View, int>);
    static_assert(!std::is_assignable_v<ReadOnlyView, Pair>);
    static_assert(!std::is_assignable_v<RepeatingView, Pair>);
    static_assert(!std::is_assignable_v<RepeatingView, int>);
    static_assert(std::is_same_v<decltype(std::declval<ReadOnlyView>()[0]), const int&>);

    /// @brief Says whether @p pair holds @p first and @p second.
    constexpr bool holds(const Pair& pair, int first, int second)
    {
        return pair[0] == first && pair[1] == second;
    }

    /// @brief Assigns to views of a pair.
    constexpr bool assigns()
    {
        Pair pair(1, 2);
        pair.swizzle<0, 1>() = pair.swizzle<1, 0>();
        const bool is_swapped = holds(pair, 2, 1);
        pair.swizzle<1, 0>() = Pair(5, 6);
        const bool is_reversed = holds(pair, 6, 5);
        pair.swizzle<1>() = 9;
        const bool is_one_written = holds(pair, 6, 9);
        pair.swizzle<0, 1>() = 4;
        return is_swapped && is_reversed && is_one_written && holds(pair, 4, 4);
    }
    static_assert(assigns());
} // namespace SwizzleChecks
