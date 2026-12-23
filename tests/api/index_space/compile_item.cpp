/**************************************************************************/
/* compile_item.cpp                                                       */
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
 * @file compile_item.cpp
 * @brief Checks at compile time what an item says about its place.
 * @author Mustafa Garip
 * @see tests/api/index_space/README.md
 */

#include <SushiSYCL/index_space/item.hpp>

#include <cstddef>
#include <type_traits>

using sycl::item;

namespace
{
    /// @brief Is the last item but one of a 2 by 3 by 4 range.
    inline constexpr item<3, false> K_ITEM({2, 3, 4}, {1, 2, 2});
} // namespace

static_assert(K_ITEM.get_linear_id() == 22);
static_assert(K_ITEM.get_id() == sycl::id<3>(1, 2, 2) && K_ITEM.get_id(1) == 2 && K_ITEM[0] == 1);
static_assert(K_ITEM.get_range() == sycl::range<3>(2, 3, 4) && K_ITEM.get_range(2) == 4);
static_assert(item<3>(K_ITEM).get_offset() == sycl::id<3>());

static_assert(std::is_convertible_v<item<1, false>, std::size_t>);
static_assert(!std::is_convertible_v<item<2, false>, std::size_t>);
static_assert(std::is_convertible_v<item<2, false>, item<2, true>>);
static_assert(!std::is_convertible_v<item<2, true>, item<2, false>>);
