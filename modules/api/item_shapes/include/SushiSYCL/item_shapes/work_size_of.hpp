/**************************************************************************/
/* work_size_of.hpp                                                       */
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
 * @file work_size_of.hpp
 * @brief Declares the size of a launch over a range of SYCL.
 * @author Mustafa Garip
 * @see modules/api/item_shapes/README.md
 */

#pragma once

#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns @p extent in three dimensions; those it lacks come first and count 1.
    template <int Dimensions>
    [[nodiscard]] constexpr WorkSize work_size_of(const sycl::range<Dimensions>& extent) noexcept
    {
        WorkSize size;
        for (int dimension = 0; dimension < Dimensions; ++dimension)
        {
            size.counts[3 - Dimensions + dimension] = extent[dimension];
        }
        return size;
    }
} // namespace SushiSYCL::Api
