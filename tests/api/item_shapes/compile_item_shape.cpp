/**************************************************************************/
/* compile_item_shape.cpp                                                 */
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
 * @file compile_item_shape.cpp
 * @brief Checks at compile time how a range of SYCL fills a launch.
 * @author Mustafa Garip
 * @see tests/api/item_shapes/README.md
 */

#include <SushiSYCL/item_shapes/item_shape.hpp>

#include <cstddef>

#include <SushiSYCL/commands/is_launch_shape.hpp>

using SushiSYCL::is_launch_shape_v;
using SushiSYCL::Api::ItemShape;

namespace
{
    /// @brief Takes an item and keeps its linear index.
    struct KeepLinearId
    {
            constexpr void operator()(sycl::item<2> item) const
            {
                *linear = item.get_linear_id();
            }

            std::size_t* linear;
    };

    /// @brief Takes an id.
    struct TakesAnId
    {
            void operator()(sycl::id<2> index) const;
    };

    /// @brief Takes a number.
    struct TakesANumber
    {
            void operator()(int index) const;
    };

    /// @brief Returns whether the kernel gets the item at the last two of the three indices.
    constexpr bool gives_the_item_at_the_indices()
    {
        std::size_t linear = 0;
        ItemShape<2>({4, 10}).run_item(KeepLinearId{&linear}, 0, 3, 7);
        return linear == 37;
    }
} // namespace

static_assert(gives_the_item_at_the_indices());
static_assert(ItemShape<2>({4, 10}).global_size().counts[0] == 1);
static_assert(ItemShape<2>({4, 10}).global_size().counts[1] == 4);
static_assert(ItemShape<2>({4, 10}).global_size().counts[2] == 10);
static_assert(ItemShape<2>({4, 10}).item_count() == 40);
static_assert(ItemShape<2>({4, 10}).indices_of(37).row == 3);
static_assert(ItemShape<2>({4, 10}).indices_of(37).column == 7);
static_assert(is_launch_shape_v<ItemShape<2>, KeepLinearId>);
static_assert(is_launch_shape_v<ItemShape<2>, TakesAnId>);
static_assert(is_launch_shape_v<ItemShape<1>, TakesANumber>);
static_assert(!is_launch_shape_v<ItemShape<2>, TakesANumber>);
