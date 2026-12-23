/**************************************************************************/
/* element_slice.hpp                                                      */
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
 * @file element_slice.hpp
 * @brief Declares what a subscript with one index leaves of several dimensions.
 * @author Mustafa Garip
 * @see modules/api/memory_spaces/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::Api
{
    /// @brief Holds the elements that remain once the slower dimensions have an index.
    template <typename Element, int Dimensions>
    class ElementSlice final
    {
        public:
            /// @brief Holds the elements from @p first on, with @p counts of them per dimension.
            constexpr ElementSlice(Element* first, const std::size_t* counts) noexcept
                : first_(first)
            {
                for (int dimension = 0; dimension < Dimensions; ++dimension)
                {
                    counts_[dimension] = counts[dimension];
                }
            }

            /// @brief Returns the element at @p index, or what remains when more dimensions follow.
            [[nodiscard]] constexpr decltype(auto) operator[](std::size_t index) const noexcept
            {
                if constexpr (Dimensions == 1)
                {
                    return (first_[index]);
                }
                else
                {
                    std::size_t step = 1;
                    for (int dimension = 1; dimension < Dimensions; ++dimension)
                    {
                        step *= counts_[dimension];
                    }
                    return ElementSlice<Element, Dimensions - 1>(first_ + index * step,
                                                                 counts_ + 1);
                }
            }

        private:
            Element* first_;
            std::size_t counts_[Dimensions] = {};
    };
} // namespace SushiSYCL::Api
