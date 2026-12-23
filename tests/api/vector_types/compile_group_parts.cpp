/**************************************************************************/
/* compile_group_parts.cpp                                                */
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
 * @file compile_group_parts.cpp
 * @brief Checks which parts a group is put together from.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/group_parts.hpp>

#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace GroupPartsChecks
{
    using SushiSYCL::Api::are_parts_v;
    using SushiSYCL::Api::fill_from_parts;
    using sycl::marray;
    using sycl::vec;

    static_assert(are_parts_v<vec<int, 4>, int, vec<int, 2>, int>);
    static_assert(are_parts_v<vec<int, 4>, float, char, long, bool>);
    static_assert(!are_parts_v<vec<int, 4>, int, vec<int, 2>>);
    static_assert(!are_parts_v<vec<int, 4>, vec<int, 4>, int>);
    static_assert(!are_parts_v<vec<int, 4>, vec<int, 4>>);
    static_assert(!are_parts_v<vec<int, 2>, int, int*>);
    static_assert(!are_parts_v<vec<int, 4>, vec<float, 2>, vec<float, 2>>);
    static_assert(are_parts_v<marray<int, 5>, marray<int, 3>, int, int>);

    /// @brief Fills a vector from two numbers and a view.
    constexpr bool fills()
    {
        const vec<int, 2> pair(7, 8);
        vec<int, 4> filled(0);
        fill_from_parts(filled, 5, pair.swizzle<1, 0>(), 9.0F);
        return filled[0] == 5 && filled[1] == 8 && filled[2] == 7 && filled[3] == 9;
    }
    static_assert(fills());
} // namespace GroupPartsChecks
