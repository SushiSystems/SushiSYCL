/**************************************************************************/
/* compile_simple_swizzles.cpp                                            */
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
 * @file compile_simple_swizzles.cpp
 * @brief Checks the views named by letters, which a macro of the program asks for.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#define SYCL_SIMPLE_SWIZZLES

#include <SushiSYCL/vector_types/simple_swizzles.hpp>

#include <cstddef>

#include <SushiSYCL/vector_types/vec.hpp>

namespace SimpleSwizzlesChecks
{
    using sycl::vec;

    /// @brief Says whether @p view shows the digits of @p digits, the first one first.
    template <typename View>
    constexpr bool shows(const View& view, int digits)
    {
        int shown = 0;
        for (std::size_t index = 0; index < View::size(); ++index)
        {
            shown = shown * 10 + view[static_cast<int>(index)];
        }
        return shown == digits;
    }

    constexpr vec<int, 2> K_TWO(1, 2);
    constexpr vec<int, 3> K_THREE(1, 2, 3);
    constexpr vec<int, 4> K_FOUR(1, 2, 3, 4);

    static_assert(shows(K_TWO.xx(), 11) && shows(K_TWO.yx(), 21) && shows(K_TWO.xyx(), 121));
    static_assert(shows(K_TWO.yyxy(), 2212));
    static_assert(shows(K_THREE.zy(), 32) && shows(K_THREE.zxy(), 312) &&
                  shows(K_THREE.xzyz(), 1323));
    static_assert(shows(K_FOUR.wx(), 41) && shows(K_FOUR.wzy(), 432) && shows(K_FOUR.wzyx(), 4321));
    static_assert(shows(K_FOUR.bgr(), 321) && shows(K_FOUR.rgba(), 1234) && shows(K_FOUR.aa(), 44));

    /// @brief Writes through a view named by letters.
    constexpr bool writes()
    {
        vec<int, 4> numbers(1, 2, 3, 4);
        numbers.zx() = vec<int, 2>(7, 8);
        return shows(numbers, 8274);
    }
    static_assert(writes());
} // namespace SimpleSwizzlesChecks
