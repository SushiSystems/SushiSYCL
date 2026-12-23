/**************************************************************************/
/* compile_each_element.cpp                                               */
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
 * @file compile_each_element.cpp
 * @brief Checks that a function is called with the elements of each place.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/each_element.hpp>

#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace EachElementChecks
{
    using SushiSYCL::Api::each_element;
    using SushiSYCL::Api::elements_like;
    using sycl::marray;
    using sycl::vec;

    /// @brief Says whether @p sums holds 11, 22 and 33.
    template <typename Group>
    constexpr bool are_sums(const Group& sums)
    {
        return sums[0] == 11 && sums[1] == 22 && sums[2] == 33;
    }

    /// @brief Adds two numbers.
    struct Add
    {
            template <typename Number>
            constexpr Number operator()(Number left, Number right) const
            {
                return left + right;
            }
    };

    static_assert(are_sums(each_element<vec<long, 3>>(Add{}, vec<int, 3>(1, 2, 3),
                                                      vec<int, 3>(10, 20, 30))));
    static_assert(are_sums(each_element<marray<int, 3>>(Add{}, marray<int, 3>(1, 2, 3),
                                                        marray<int, 3>(10, 20, 30))));

    constexpr vec<int, 2> K_PAIR(4, 5);
    static_assert(&elements_like<vec<int, 2>>(K_PAIR) == &K_PAIR);
    static_assert(elements_like<vec<int, 2>>(7.9)[1] == 7);
} // namespace EachElementChecks
