/**************************************************************************/
/* compile_range64.cpp                                                    */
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
 * @file compile_range64.cpp
 * @brief Checks at compile time how a range fills a launch and calls its kernel.
 * @author Mustafa Garip
 * @see tests/direct/launch_shapes/README.md
 */

#include <SushiSYCL/launch_shapes/range64.hpp>

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/is_launch_shape.hpp>

using SushiSYCL::Index64;
using SushiSYCL::Range64;

namespace
{
    /// @brief Takes the index of a plane.
    struct TakesAPlace
    {
            constexpr void operator()(Index64<2> index) const
            {
                *row = index[0];
                *column = index[1];
            }

            std::uint64_t* row;
            std::uint64_t* column;
    };

    /// @brief Returns whether the kernel gets the last two of the three indices.
    constexpr bool gives_the_last_indices()
    {
        std::uint64_t row = 0;
        std::uint64_t column = 0;
        Range64(8, 9).run_item(TakesAPlace{&row, &column}, 1, 2, 3);
        return row == 2 && column == 3;
    }
} // namespace

static_assert(gives_the_last_indices());
static_assert(std::is_same_v<decltype(Range64(8, 9)), Range64<2>>);
static_assert(Range64(8, 9).global_size().counts[0] == 1);
static_assert(Range64(8, 9).global_size().counts[1] == 8);
static_assert(Range64(8, 9).global_size().counts[2] == 9);
static_assert(Range64(8).local_size().is_empty());
static_assert(Range64(8, 9).item_count() == 72);
static_assert(Range64(8, 9).indices_of(29).row == 3 && Range64(8, 9).indices_of(29).column == 2);
static_assert(SushiSYCL::is_launch_shape_v<Range64<2>, TakesAPlace>);
static_assert(!SushiSYCL::is_launch_shape_v<Range64<3>, TakesAPlace>);
