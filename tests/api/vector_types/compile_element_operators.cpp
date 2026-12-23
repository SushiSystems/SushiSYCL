/**************************************************************************/
/* compile_element_operators.cpp                                          */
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
 * @file compile_element_operators.cpp
 * @brief Checks each operator at every place, for vectors, views and math arrays.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/element_operators.hpp>

#include <cstddef>
#include <type_traits>
#include <utility>

#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace ElementOperatorsChecks
{
    using sycl::marray;
    using sycl::vec;

    /// @brief Says whether two groups hold the same elements.
    template <typename Group>
    constexpr bool are_equal(const Group& left, const Group& right)
    {
        bool is_equal = true;
        for (std::size_t index = 0; index < Group::size(); ++index)
        {
            is_equal = is_equal && left[index] == right[index];
        }
        return is_equal;
    }

    using Int2 = vec<int, 2>;
    constexpr Int2 K_LEFT(13, -6);
    constexpr Int2 K_RIGHT(5, 2);

    static_assert(are_equal(K_LEFT + K_RIGHT, Int2(13 + 5, -6 + 2)));
    static_assert(are_equal(K_LEFT - K_RIGHT, Int2(13 - 5, -6 - 2)));
    static_assert(are_equal(K_LEFT * K_RIGHT, Int2(13 * 5, -6 * 2)));
    static_assert(are_equal(K_LEFT / K_RIGHT, Int2(13 / 5, -6 / 2)));
    static_assert(are_equal(K_LEFT % K_RIGHT, Int2(13 % 5, -6 % 2)));
    static_assert(are_equal(K_LEFT << K_RIGHT, Int2(13 << 5, -6 * 4)));
    static_assert(are_equal(K_LEFT >> K_RIGHT, Int2(13 >> 5, -6 >> 2)));
    static_assert(are_equal(K_LEFT & K_RIGHT, Int2(13 & 5, -6 & 2)));
    static_assert(are_equal(K_LEFT | K_RIGHT, Int2(13 | 5, -6 | 2)));
    static_assert(are_equal(K_LEFT ^ K_RIGHT, Int2(13 ^ 5, -6 ^ 2)));

    static_assert(are_equal(K_LEFT == K_RIGHT, Int2(0, 0)));
    static_assert(are_equal(K_LEFT != K_RIGHT, Int2(-1, -1)));
    static_assert(are_equal(K_LEFT < K_RIGHT, Int2(0, -1)));
    static_assert(are_equal(K_LEFT > K_RIGHT, Int2(-1, 0)));
    static_assert(are_equal(K_LEFT <= K_RIGHT, Int2(0, -1)));
    static_assert(are_equal(K_LEFT >= K_RIGHT, Int2(-1, 0)));
    static_assert(are_equal(K_LEFT && K_RIGHT, Int2(-1, -1)));
    static_assert(are_equal(K_LEFT || K_RIGHT, Int2(-1, -1)));

    static_assert(are_equal(K_LEFT - 1, Int2(12, -7)) && are_equal(1 - K_LEFT, Int2(-12, 7)));
    static_assert(are_equal(+K_LEFT, K_LEFT) && are_equal(-K_LEFT, Int2(-13, 6)));
    static_assert(are_equal(~K_LEFT, Int2(~13, ~-6)) && are_equal(!Int2(0, 3), Int2(-1, 0)));

    using Bools = marray<bool, 2>;
    using Floats = marray<float, 2>;
    static_assert(are_equal(Floats(1, 2) + Floats(3, 4), Floats(4, 6)));
    static_assert(are_equal(2.0F * Floats(1, 2), Floats(2, 4)));
    static_assert(are_equal(Floats(1, 2) < Floats(2, 1), Bools(true, false)));
    static_assert(are_equal(!Floats(0, 1), Bools(true, false)));
    static_assert(are_equal(Bools(true, false) || Bools(false, false), Bools(true, false)));

    constexpr vec<float, 2> K_HALVES(0.5F, 1.5F);
    static_assert(are_equal(K_HALVES < 1, Int2(-1, 0)));
    static_assert(are_equal(K_LEFT.swizzle<1, 0>() + K_RIGHT, Int2(-1, 15)));
    static_assert(are_equal(K_LEFT.swizzle<1, 0>() - K_RIGHT.swizzle<1, 0>(), Int2(-8, 8)));

    /// @brief Applies operators that change a vector, a view and a math array.
    constexpr bool changes()
    {
        Int2 vector(1, 2);
        (vector += 3) *= Int2(2, 3);
        const bool is_vector = are_equal(vector, Int2(8, 15)) && are_equal(vector++, Int2(8, 15)) &&
                               are_equal(--vector, Int2(8, 15));
        vector.swizzle<1>() -= 5;
        ++vector.swizzle<0>();
        marray<int, 2> array(1, 2);
        array <<= marray<int, 2>(3, 1);
        array |= 1;
        return is_vector && are_equal(vector, Int2(9, 10)) &&
               are_equal(array, marray<int, 2>(9, 5));
    }
    static_assert(changes());

    /// @brief Says whether @p Left and @p Right can be added.
    template <typename Left, typename Right, typename = void>
    constexpr bool K_ADDS = false;
    template <typename Left, typename Right>
    constexpr bool
        K_ADDS<Left, Right, std::void_t<decltype(std::declval<Left>() + std::declval<Right>())>> =
            true;

    static_assert(K_ADDS<Int2, int> && K_ADDS<int, Int2> && K_ADDS<Int2, Int2>);
    static_assert(!K_ADDS<Int2, vec<int, 3>> && !K_ADDS<Int2, vec<float, 2>>);
    static_assert(!K_ADDS<vec<std::byte, 2>, vec<std::byte, 2>>);
    static_assert(are_equal(vec<std::byte, 2>(std::byte{6}, std::byte{1}) & std::byte{3},
                            vec<std::byte, 2>(std::byte{2}, std::byte{1})));
} // namespace ElementOperatorsChecks
