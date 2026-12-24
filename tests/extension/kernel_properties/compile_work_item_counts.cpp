/**************************************************************************/
/* compile_work_item_counts.cpp                                           */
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
 * @file compile_work_item_counts.cpp
 * @brief Checks the numbers of a size and their place in a launch.
 * @author Mustafa Garip
 * @see tests/extension/kernel_properties/README.md
 */

#include <SushiSYCL/kernel_properties/work_item_counts.hpp>

using SushiSYCL::Extension::note_dimensions;
using SushiSYCL::Extension::WorkItemCounts;

namespace WorkItemCountsChecks
{
    /// @brief Returns the dimensions noted for a property of @p First and one of @p Second.
    template <typename First, typename Second>
    constexpr int dimensions_of()
    {
        int dimensions = 0;
        note_dimensions<First>(dimensions);
        note_dimensions<Second>(dimensions);
        return dimensions;
    }
} // namespace WorkItemCountsChecks

static_assert(WorkItemCounts<4, 8>{}[0] == 4 && WorkItemCounts<4, 8>{}[1] == 8);
static_assert(WorkItemCounts<4, 8>::work_size().counts[0] == 1);
static_assert(WorkItemCounts<4, 8>::work_size().counts[1] == 4);
static_assert(WorkItemCounts<4, 8>::work_size().counts[2] == 8);
static_assert(WorkItemCountsChecks::dimensions_of<WorkItemCounts<4, 8>, WorkItemCounts<1, 2>>() ==
              2);
static_assert(WorkItemCountsChecks::dimensions_of<WorkItemCounts<4>, WorkItemCounts<1, 2>>() == -1);
