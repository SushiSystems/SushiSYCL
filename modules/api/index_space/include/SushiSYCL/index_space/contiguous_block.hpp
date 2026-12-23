/**************************************************************************/
/* contiguous_block.hpp                                                   */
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
 * @file contiguous_block.hpp
 * @brief Says whether a block of elements lies side by side.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns whether a block of @p shape elements inside @p extent ones, the last dimension
    /// fastest, has no other element between its first and its last.
    template <int Dimensions>
    [[nodiscard]] constexpr bool is_contiguous_block(const sycl::range<Dimensions>& shape,
                                                     const sycl::range<Dimensions>& extent) noexcept
    {
        // Behind the first dimension with more than one place, each one has to be whole.
        bool is_single_so_far = true;
        bool is_contiguous = true;
        for (int dimension = 0; dimension < Dimensions; ++dimension)
        {
            is_contiguous =
                is_contiguous && (is_single_so_far || shape[dimension] == extent[dimension]);
            is_single_so_far = is_single_so_far && shape[dimension] == 1;
        }
        return is_contiguous || shape.size() == 0;
    }
} // namespace SushiSYCL::Api
