/**************************************************************************/
/* compile_index_vector.cpp                                               */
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
 * @file compile_index_vector.cpp
 * @brief Checks at compile time the operators ranges and ids share.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/index_vector.hpp>

#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>

using sycl::id;
using sycl::range;

namespace
{
    /// @brief Returns whether each assignment changes its left side dimension by dimension.
    constexpr bool assigns_in_each_dimension()
    {
        id<2> index(1, 2);
        index += id<2>(3, 4);
        index *= 2;
        const id<2> before = index++;
        --index;
        ++index;
        return before == id<2>(8, 12) && index == id<2>(9, 13);
    }
} // namespace

static_assert(range<2>(6, 9) / range<2>(2, 3) == range<2>(3, 3));
static_assert(range<2>(6, 9) - 1 == range<2>(5, 8));
static_assert(10 - range<2>(6, 9) == range<2>(4, 1));
static_assert((range<2>(6, 9) % 4 << 1) == range<2>(4, 2));
static_assert((id<2>(6, 9) < id<2>(7, 7)) == id<2>(1, 0));
static_assert((id<2>(6, 0) && 1) == id<2>(1, 0));
static_assert(-id<2>(1, 0) == id<2>(static_cast<std::size_t>(-1), 0));
static_assert(range<3>(1, 2, 3) != range<3>(1, 2, 4));
static_assert(assigns_in_each_dimension());
