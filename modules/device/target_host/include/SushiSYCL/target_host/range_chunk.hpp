/**************************************************************************/
/* range_chunk.hpp                                                        */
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
 * @file range_chunk.hpp
 * @brief Declares a part of a kernel's range and the loop over its items.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::TargetHost
{
    /**
     * @brief Names consecutive items of a three-dimensional range, counted with the last dimension
     *        varying fastest.
     *
     * A range of fewer dimensions fills the last ones and holds 1 in the others.
     */
    struct RangeChunk
    {
            std::uint64_t range[3]; /**< Holds the size of the whole range; no entry is 0. */
            std::uint64_t first;    /**< Counts the items before the chunk. */
            std::uint64_t last;     /**< Counts the items up to the chunk's end. */
    };

    /**
     * @brief Calls @p visit with the three indices of every item of @p chunk, in counting order.
     *
     * The innermost loop runs over the last dimension alone, so the compiler can vectorise it.
     */
    template <typename Visit>
    void visit_chunk(const RangeChunk& chunk, Visit&& visit)
    {
        const std::uint64_t row_size = chunk.range[2];
        std::uint64_t item = chunk.first;
        while (item < chunk.last)
        {
            const std::uint64_t row = item / row_size;
            const std::uint64_t row_start = row * row_size;
            const std::uint64_t slice = row / chunk.range[1];
            const std::uint64_t row_in_slice = row % chunk.range[1];
            const std::uint64_t row_left = row_size - (item - row_start);
            const std::uint64_t chunk_left = chunk.last - item;
            const std::uint64_t count = row_left < chunk_left ? row_left : chunk_left;
            const std::uint64_t column = item - row_start;
            for (std::uint64_t offset = 0; offset < count; ++offset)
            {
                visit(slice, row_in_slice, column + offset);
            }
            item += count;
        }
    }
} // namespace SushiSYCL::TargetHost
