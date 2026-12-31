/**************************************************************************/
/* compile_is_launch_shape.cpp                                            */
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
 * @file compile_is_launch_shape.cpp
 * @brief Checks at compile time which types are the index space of a kernel.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/is_launch_shape.hpp>

#include <cstdint>

#include <SushiSYCL/commands/item_indices.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace LaunchShapeChecks
{
    /// @brief Takes a column.
    struct TakesAColumn
    {
            void operator()(std::uint64_t column) const;
    };

    /// @brief Takes nothing.
    struct TakesNothing
    {
            void operator()() const;
    };

    /// @brief Gives a kernel its column and does not say how to find it.
    struct UnnumberedColumns
    {
            SushiSYCL::WorkSize global_size() const;
            SushiSYCL::WorkSize local_size() const;

            /// @brief Exists for the kernels that take a column.
            template <typename Kernel>
            auto run_item(const Kernel& kernel, std::uint64_t slice, std::uint64_t row,
                          std::uint64_t column) const -> decltype(kernel(column));
    };

    /// @brief Finds the column too.
    struct Columns : UnnumberedColumns
    {
            std::uint64_t item_count() const;
            SushiSYCL::ItemIndices indices_of(std::uint64_t item) const;
    };

    /// @brief Gives a kernel its column in a group and does not count the groups.
    struct UncountedGroups
    {
            SushiSYCL::WorkSize global_size() const;
            SushiSYCL::WorkSize local_size() const;

            /// @brief Exists for the kernels that take a column.
            template <typename Kernel>
            auto run_item(const Kernel& kernel, const SushiSYCL::WorkItemPlace& place) const
                -> decltype(kernel(place.local[2]));
    };

    /// @brief Counts the groups too.
    struct Groups : UncountedGroups
    {
            SushiSYCL::WorkSize group_counts() const;
    };
} // namespace LaunchShapeChecks

using namespace LaunchShapeChecks;

static_assert(SushiSYCL::is_launch_shape_v<Columns, TakesAColumn>);
static_assert(!SushiSYCL::is_launch_shape_v<Columns, TakesNothing>);
static_assert(!SushiSYCL::is_launch_shape_v<UnnumberedColumns, TakesAColumn>);
static_assert(!SushiSYCL::is_launch_shape_v<SushiSYCL::WorkSize, TakesAColumn>);
static_assert(SushiSYCL::is_launch_shape_v<Groups, TakesAColumn>);
static_assert(!SushiSYCL::is_launch_shape_v<Groups, TakesNothing>);
static_assert(!SushiSYCL::is_launch_shape_v<UncountedGroups, TakesAColumn>);
static_assert(SushiSYCL::runs_group_items_v<Groups, TakesAColumn>);
static_assert(!SushiSYCL::runs_group_items_v<Columns, TakesAColumn>);
