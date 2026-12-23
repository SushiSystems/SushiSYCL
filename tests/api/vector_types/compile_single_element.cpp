/**************************************************************************/
/* compile_single_element.cpp                                             */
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
 * @file compile_single_element.cpp
 * @brief Checks that a group of one element converts to it.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/single_element.hpp>

#include <type_traits>

#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace SingleElementChecks
{
    using sycl::marray;
    using sycl::vec;

    static_assert(int{vec<int, 1>(4)} == 4);
    static_assert(static_cast<double>(vec<int, 1>(4)) == 4.0);
    static_assert(static_cast<bool>(marray<int, 1>(3)));

    static_assert(std::is_convertible_v<vec<float, 1>, float>);
    static_assert(std::is_convertible_v<marray<float, 1>, float>);
    static_assert(!std::is_convertible_v<vec<float, 1>, double*>);
    static_assert(!std::is_constructible_v<float, vec<float, 2>>);
    static_assert(!std::is_constructible_v<float, marray<float, 2>>);
} // namespace SingleElementChecks
