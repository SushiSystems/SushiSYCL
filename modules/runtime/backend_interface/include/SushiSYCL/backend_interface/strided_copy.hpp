/**************************************************************************/
/* strided_copy.hpp                                                       */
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
 * @file strided_copy.hpp
 * @brief Declares a copy of rows that lie apart in memory.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::Runtime
{
    /// @brief Holds a copy of equal rows, grouped into slices; every distance is in bytes.
    struct StridedCopy
    {
            void* destination = nullptr;              /**< Points to the first row written. */
            const void* source = nullptr;             /**< Points to the first row read. */
            std::size_t row_size = 0;                 /**< Counts the bytes of a row. */
            std::size_t row_count = 1;                /**< Counts the rows of a slice. */
            std::size_t slice_count = 1;              /**< Counts the slices. */
            std::size_t destination_row_stride = 0;   /**< Parts the rows written. */
            std::size_t destination_slice_stride = 0; /**< Parts the slices written. */
            std::size_t source_row_stride = 0;        /**< Parts the rows read. */
            std::size_t source_slice_stride = 0;      /**< Parts the slices read. */
    };
} // namespace SushiSYCL::Runtime
