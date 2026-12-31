/**************************************************************************/
/* compile_place_shape.cpp                                                */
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
 * @file compile_place_shape.cpp
 * @brief Checks that a kernel gets the place of its work-item as it is.
 * @author Mustafa Garip
 * @see tests/direct/launch_shapes/README.md
 */

#include <SushiSYCL/launch_shapes/place_shape.hpp>

#include <cstdint>

#include <SushiSYCL/commands/is_launch_shape.hpp>

using SushiSYCL::PlaceShape;

namespace PlaceShapeChecks
{
    /// @brief Keeps the last index of the group and of the work-item.
    struct KeepPlace
    {
            std::uint64_t* sum; /**< Gets 100 times the group and the work-item. */

            constexpr void operator()(const SushiSYCL::WorkItemPlace& place) const
            {
                *sum = place.group[2] * 100 + place.local[2];
            }
    };

    inline constexpr PlaceShape K_SHAPE({{1, 1, 12}}, {{1, 1, 4}});

    /// @brief Returns what the kernel keeps for a work-item.
    constexpr std::uint64_t kept()
    {
        std::uint64_t sum = 0;
        K_SHAPE.run_item(KeepPlace{&sum}, {{0, 0, 2}, {0, 0, 3}});
        return sum;
    }
} // namespace PlaceShapeChecks

static_assert(PlaceShapeChecks::kept() == 203);
static_assert(PlaceShapeChecks::K_SHAPE.global_size().counts[2] == 12);
static_assert(PlaceShapeChecks::K_SHAPE.local_size().counts[2] == 4);
static_assert(PlaceShapeChecks::K_SHAPE.group_counts().counts[2] == 3);
static_assert(SushiSYCL::is_launch_shape_v<PlaceShape, PlaceShapeChecks::KeepPlace>);
