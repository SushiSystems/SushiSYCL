/**************************************************************************/
/* compile_byte_rows.cpp                                                  */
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
 * @file compile_byte_rows.cpp
 * @brief Checks at compile time how the bytes of a block lie.
 * @author Mustafa Garip
 * @see tests/api/queues/README.md
 */

#include <SushiSYCL/queues/byte_rows.hpp>

using SushiSYCL::Api::byte_rows_of;
using SushiSYCL::Api::ByteRows;
using SushiSYCL::Api::single_row;

/// @brief Says whether the rows of a block of 2 x 3 x 4 numbers in one of 5 x 6 x 7 are right.
constexpr bool has_right_rows()
{
    const ByteRows rows = byte_rows_of(sycl::range<3>(2, 3, 4), sycl::range<3>(5, 6, 7), 4);
    return rows.row_size == 16 && rows.row_count == 3 && rows.slice_count == 2 &&
           rows.row_stride == 28 && rows.slice_stride == 168;
}

static_assert(has_right_rows());
static_assert(byte_rows_of(sycl::range<1>(3), sycl::range<1>(9), 4).row_size == 12);
static_assert(byte_rows_of(sycl::range<2>(3, 2), sycl::range<2>(9, 8), 4).row_count == 3);
static_assert(single_row(12).row_size == 12 && single_row(12).row_count == 1);
