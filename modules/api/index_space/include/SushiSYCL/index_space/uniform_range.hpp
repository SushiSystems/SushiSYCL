/**************************************************************************/
/* uniform_range.hpp                                                      */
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
 * @file uniform_range.hpp
 * @brief Makes ranges whose dimensions are alike.
 * @author Mustafa Garip
 * @see modules/api/index_space/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/index_space/range.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns a range with @p count in each dimension.
    template <int Dimensions>
    [[nodiscard]] constexpr sycl::range<Dimensions> uniform_range(std::size_t count) noexcept
    {
        if constexpr (Dimensions == 1)
        {
            return {count};
        }
        else if constexpr (Dimensions == 2)
        {
            return {count, count};
        }
        else
        {
            return {count, count, count};
        }
    }
} // namespace SushiSYCL::Api
