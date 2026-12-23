/**************************************************************************/
/* linear_index.hpp                                                       */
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
 * @file linear_index.hpp
 * @brief Declares the number of a place within its range.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/index_space/id.hpp>
#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns how many places of @p extent come before @p place, the last dimension fastest.
    template <int Dimensions>
    [[nodiscard]] constexpr std::size_t linear_index(const sycl::id<Dimensions>& place,
                                                     const sycl::range<Dimensions>& extent) noexcept
    {
        std::size_t linear = place[0];
        for (int dimension = 1; dimension < Dimensions; ++dimension)
        {
            linear = linear * extent[dimension] + place[dimension];
        }
        return linear;
    }
} // namespace SushiSYCL::Api
