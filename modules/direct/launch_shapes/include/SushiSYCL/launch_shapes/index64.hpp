/**************************************************************************/
/* index64.hpp                                                            */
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
 * @file index64.hpp
 * @brief Declares the index of a work-item in a range of any size.
 * @author Mustafa Garip
 * @see modules/direct/launch_shapes/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/launch_shapes/single_index.hpp>

namespace SushiSYCL
{
    /// @brief Holds the indices of one work-item, 64 bits wide.
    /// @tparam Dimensions 1, 2 or 3.
    template <int Dimensions>
    class Index64 final : public SingleIndex<Index64<Dimensions>, Dimensions, std::uint64_t>
    {
            static_assert(Dimensions >= 1 && Dimensions <= 3, "An index has 1, 2 or 3 dimensions.");

        public:
            /// @brief Holds the last @p Dimensions of the three indices.
            constexpr Index64(std::uint64_t slice, std::uint64_t row, std::uint64_t column) noexcept
                : values_{slice, row, column}
            {
            }

            /// @brief Returns the index in dimension @p dimension.
            /// @pre 0 <= dimension < Dimensions
            [[nodiscard]] constexpr std::uint64_t operator[](int dimension) const noexcept
            {
                return values_[3 - Dimensions + dimension];
            }

        private:
            std::uint64_t values_[3];
    };
} // namespace SushiSYCL
