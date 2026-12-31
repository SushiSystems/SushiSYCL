/**************************************************************************/
/* range_item.hpp                                                         */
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
 * @file range_item.hpp
 * @brief Declares how a numbered work-item finds its place in a plain range.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/commands/item_indices.hpp>

namespace SushiSYCL
{
    /// @brief Says how the groups of a launch meet the end of its plain range.
    enum class RangeEnd : std::uint8_t
    {
        Passed, /**< The last group may have work-items past the end. */
        Met     /**< No work-item is past the end. */
    };

    /**
     * @brief Runs @p argument for the item numbered @p item of a plain range.
     *
     * @tparam End Says whether an item may be past the end, where it runs nothing.
     */
    template <RangeEnd End, typename Argument>
    [[gnu::always_inline]] inline void run_range_item(const Argument& argument, std::uint64_t item)
    {
        if constexpr (End == RangeEnd::Passed)
        {
            if (item >= argument.shape.item_count())
            {
                return;
            }
        }
        const ItemIndices indices = argument.shape.indices_of(item);
        // The kernel's body stands where it is called, so it is called at one place.
        argument(indices.slice, indices.row, indices.column);
    }
} // namespace SushiSYCL
