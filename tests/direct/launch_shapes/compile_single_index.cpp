/**************************************************************************/
/* compile_single_index.cpp                                               */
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
 * @file compile_single_index.cpp
 * @brief Checks at compile time which indices convert to a number.
 * @author Mustafa Garip
 * @see tests/direct/launch_shapes/README.md
 */

#include <SushiSYCL/launch_shapes/single_index.hpp>

#include <type_traits>

namespace
{
    /// @brief Holds 7 in each dimension.
    template <int Dimensions>
    struct Sevens : SushiSYCL::SingleIndex<Sevens<Dimensions>, Dimensions, int>
    {
            constexpr int operator[](int /*dimension*/) const noexcept
            {
                return 7;
            }
    };
} // namespace

static_assert(int{Sevens<1>{}} == 7);
static_assert(!std::is_convertible_v<Sevens<2>, int>);
static_assert(std::is_empty_v<Sevens<1>>);
