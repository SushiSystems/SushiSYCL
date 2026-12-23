/**************************************************************************/
/* compile_element_names.cpp                                              */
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
 * @file compile_element_names.cpp
 * @brief Checks which element each name returns.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/element_names.hpp>

#include <SushiSYCL/vector_types/vec.hpp>

namespace ElementNamesChecks
{
    using sycl::vec;

    constexpr vec<int, 4> K_FOUR(10, 11, 12, 13);
    static_assert(K_FOUR.x() == 10 && K_FOUR.y() == 11 && K_FOUR.z() == 12 && K_FOUR.w() == 13);
    static_assert(K_FOUR.r() == 10 && K_FOUR.g() == 11 && K_FOUR.b() == 12 && K_FOUR.a() == 13);
    static_assert(K_FOUR.s0() == 10 && K_FOUR.s1() == 11 && K_FOUR.s2() == 12 && K_FOUR.s3() == 13);

    constexpr vec<int, 16> K_SIXTEEN(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15);
    static_assert(K_SIXTEEN.s4() == 4 && K_SIXTEEN.s5() == 5 && K_SIXTEEN.s6() == 6);
    static_assert(K_SIXTEEN.s7() == 7 && K_SIXTEEN.s8() == 8 && K_SIXTEEN.s9() == 9);
    static_assert(K_SIXTEEN.sA() == 10 && K_SIXTEEN.sB() == 11 && K_SIXTEEN.sC() == 12);
    static_assert(K_SIXTEEN.sD() == 13 && K_SIXTEEN.sE() == 14 && K_SIXTEEN.sF() == 15);

    static_assert(vec<int, 1>(3).x() == 3 && vec<int, 2>(3, 4).y() == 4);
    static_assert(vec<int, 3>(3, 4, 5).z() == 5 && K_SIXTEEN.lo().s7() == 7);

    /// @brief Writes to elements by their names.
    constexpr bool writes()
    {
        vec<int, 4> numbers(0);
        numbers.x() = 1;
        numbers.a() = 2;
        numbers.swizzle<2, 1>().y() = 3;
        return numbers[0] == 1 && numbers[1] == 3 && numbers[2] == 0 && numbers[3] == 2;
    }
    static_assert(writes());
} // namespace ElementNamesChecks
