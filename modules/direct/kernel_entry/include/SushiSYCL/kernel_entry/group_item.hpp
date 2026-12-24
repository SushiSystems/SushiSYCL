/**************************************************************************/
/* group_item.hpp                                                         */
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
 * @file group_item.hpp
 * @brief Declares how a work-item of a launch with work-groups learns its place.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace SushiSYCL
{
    /**
     * @brief Runs @p argument for the work-item at @p place.
     *
     * A device that takes fewer groups in a slow dimension than the launch has gets all groups in
     * the last dimension. The number of a group there holds its three indices.
     */
    template <typename Argument>
    [[gnu::always_inline]] inline void run_group_item(const Argument& argument, WorkItemPlace place)
    {
        const WorkSize global = argument.shape.global_size();
        const WorkSize local = argument.shape.local_size();
        const std::uint64_t number = place.group[2];
        // The counts of missing dimensions are constants, so a line of groups has no branch.
        const bool has_lines =
            global.counts[0] != local.counts[0] || global.counts[1] != local.counts[1];
        // A number past the end of the last dimension exists in a launch of one line alone.
        if (has_lines && number * local.counts[2] >= global.counts[2])
        {
            const std::uint64_t columns = global.counts[2] / local.counts[2];
            const std::uint64_t rows = global.counts[1] / local.counts[1];
            const std::uint64_t line = number / columns;
            const std::uint64_t slice = line / rows;
            place.group[0] = slice;
            place.group[1] = line - slice * rows;
            place.group[2] = number - line * columns;
        }
        argument(place);
    }
} // namespace SushiSYCL
