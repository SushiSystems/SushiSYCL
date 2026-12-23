/**************************************************************************/
/* compile_vector_views.cpp                                               */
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
 * @file compile_vector_views.cpp
 * @brief Checks which elements each view shows.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/vector_views.hpp>

#include <SushiSYCL/vector_types/vec.hpp>

namespace VectorViewsChecks
{
    using SushiSYCL::Api::is_vector_size_v;
    using sycl::vec;

    static_assert(is_vector_size_v<1> && is_vector_size_v<3> && is_vector_size_v<16>);
    static_assert(!is_vector_size_v<0> && !is_vector_size_v<5> && !is_vector_size_v<12>);

    /// @brief Says whether @p view shows two numbers.
    template <typename View>
    constexpr bool shows(const View& view, int first, int second)
    {
        return View::size() == 2 && view[0] == first && view[1] == second;
    }

    constexpr vec<int, 4> K_FOUR(10, 11, 12, 13);
    static_assert(shows(K_FOUR.lo(), 10, 11) && shows(K_FOUR.hi(), 12, 13));
    static_assert(shows(K_FOUR.even(), 10, 12) && shows(K_FOUR.odd(), 11, 13));
    static_assert(shows(K_FOUR.swizzle<3, 0>(), 13, 10));

    constexpr vec<int, 8> K_EIGHT(0, 1, 2, 3, 4, 5, 6, 7);
    static_assert(shows(K_EIGHT.hi().lo(), 4, 5) && shows(K_EIGHT.odd().odd(), 3, 7));
    static_assert(shows(K_EIGHT.hi().odd().swizzle<1, 0>(), 7, 5));

    // Three elements are halved as four, whose last one has no value of its own.
    constexpr vec<int, 3> K_THREE(10, 11, 12);
    static_assert(shows(K_THREE.lo(), 10, 11) && shows(K_THREE.even(), 10, 12));
    static_assert(K_THREE.hi()[0] == 12 && K_THREE.odd()[0] == 11);
    static_assert(shows(K_EIGHT.swizzle<5, 6, 7>().hi(), 7, 7));
} // namespace VectorViewsChecks
