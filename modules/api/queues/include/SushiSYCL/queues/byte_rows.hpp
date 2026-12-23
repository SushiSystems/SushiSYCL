/**************************************************************************/
/* byte_rows.hpp                                                          */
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
 * @file byte_rows.hpp
 * @brief Describes how the bytes of a block of elements lie in memory.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Describes rows of bytes in slices, as distances from the first byte.
    struct ByteRows
    {
            std::size_t row_size = 0;     /**< Counts the bytes of a row. */
            std::size_t row_count = 1;    /**< Counts the rows of a slice. */
            std::size_t slice_count = 1;  /**< Counts the slices. */
            std::size_t row_stride = 0;   /**< Counts the bytes from one row to the next. */
            std::size_t slice_stride = 0; /**< Counts the bytes from one slice to the next. */
    };

    /// @brief Returns the rows of a block of @p shape elements inside @p extent ones, each of which
    /// has @p element_size bytes.
    template <int Dimensions>
    [[nodiscard]] constexpr ByteRows byte_rows_of(const sycl::range<Dimensions>& shape,
                                                  const sycl::range<Dimensions>& extent,
                                                  std::size_t element_size) noexcept
    {
        ByteRows rows;
        rows.row_size = shape[Dimensions - 1] * element_size;
        if constexpr (Dimensions > 1)
        {
            rows.row_count = shape[Dimensions - 2];
            rows.row_stride = extent[Dimensions - 1] * element_size;
        }
        if constexpr (Dimensions > 2)
        {
            rows.slice_count = shape[0];
            rows.slice_stride = extent[1] * rows.row_stride;
        }
        return rows;
    }

    /// @brief Returns the one row of @p size bytes that lie side by side.
    [[nodiscard]] constexpr ByteRows single_row(std::size_t size) noexcept
    {
        ByteRows rows;
        rows.row_size = size;
        return rows;
    }
} // namespace SushiSYCL::Api
