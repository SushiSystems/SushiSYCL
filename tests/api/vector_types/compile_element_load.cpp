/**************************************************************************/
/* compile_element_load.cpp                                               */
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
 * @file compile_element_load.cpp
 * @brief Checks where a vector reads its elements from.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/element_load.hpp>

#include <SushiSYCL/vector_types/vec.hpp>

namespace ElementLoadChecks
{
    /// @brief Reads two pairs of an array, one through a view.
    constexpr bool loads()
    {
        const int numbers[] = {1, 2, 3, 4, 5, 6};
        sycl::vec<int, 2> pair(0);
        SushiSYCL::Api::load_elements(pair, 2, numbers);
        sycl::vec<int, 4> four(0);
        four.swizzle<3, 1>().load(1, numbers);
        return pair[0] == 5 && pair[1] == 6 && four[3] == 3 && four[1] == 4 && four[0] == 0;
    }
    static_assert(loads());
} // namespace ElementLoadChecks
