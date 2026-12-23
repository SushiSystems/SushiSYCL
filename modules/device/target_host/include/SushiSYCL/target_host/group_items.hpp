/**************************************************************************/
/* group_items.hpp                                                        */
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
 * @file group_items.hpp
 * @brief Declares the loop over the work-items of a running group.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/group_context.hpp>

namespace SushiSYCL::TargetHost
{
    /**
     * @brief Calls @p visit with the places of the next work-items, until one leaves others waiting.
     *
     * A group whose kernel never waits is one plain loop. The backend calls again for the work-items
     * that have not started.
     *
     * @pre At least one work-item has not started.
     */
    template <typename Visit>
    void visit_group_items(GroupContext& context, Visit&& visit)
    {
        const std::uint64_t rows = context.local_range[1];
        const std::uint64_t columns = context.local_range[2];
        std::uint64_t item = context.started;
        std::uint64_t slice = item / columns / rows;
        std::uint64_t row = item / columns % rows;
        std::uint64_t column = item % columns;
        do
        {
            context.current = item;
            context.started = ++item;
            context.static_calls = 0;
            visit(WorkItemPlace{{context.group[0], context.group[1], context.group[2]},
                                {slice, row, column}});
            if (++column == columns)
            {
                column = 0;
                if (++row == rows)
                {
                    row = 0;
                    ++slice;
                }
            }
        } while (context.waiting == 0 && context.started == item && item < context.item_count);
    }
} // namespace SushiSYCL::TargetHost
