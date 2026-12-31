/**************************************************************************/
/* range_of.hpp                                                           */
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
 * @file range_of.hpp
 * @brief Turns the size of a launch into a range of SYCL.
 * @author Mustafa Garip
 * @see modules/api/item_shapes/README.md
 */

#pragma once

#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns the last @p Dimensions counts of @p size.
    template <int Dimensions>
    [[nodiscard]] constexpr sycl::range<Dimensions> range_of(const WorkSize& size) noexcept
    {
        if constexpr (Dimensions == 1)
        {
            return {size.counts[2]};
        }
        else if constexpr (Dimensions == 2)
        {
            return {size.counts[1], size.counts[2]};
        }
        else
        {
            return {size.counts[0], size.counts[1], size.counts[2]};
        }
    }
} // namespace SushiSYCL::Api
