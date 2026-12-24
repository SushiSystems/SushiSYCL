/**************************************************************************/
/* array_partial.hpp                                                      */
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
 * @file array_partial.hpp
 * @brief Declares the partial values one work-item keeps for an array of variables.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <new>

namespace SushiSYCL::Api
{
    /**
     * @brief Holds a partial value for each of @p Count variables.
     *
     * @tparam Element `SeededPartial` or `OptionalPartial`, whose bytes can be copied.
     */
    template <typename Element, std::size_t Count>
    class ArrayPartial final
    {
        public:
            /// @brief Holds @p start in each place.
            explicit ArrayPartial(const Element& start)
            {
                for (std::size_t place = 0; place < Count; ++place)
                {
                    ::new (static_cast<void*>(bytes_ + place * sizeof(Element))) Element(start);
                }
            }

            /// @brief Returns the first of the partial values.
            [[nodiscard]] Element* elements() noexcept
            {
                return std::launder(reinterpret_cast<Element*>(bytes_));
            }

            /// @brief Returns the first of the partial values.
            [[nodiscard]] const Element* elements() const noexcept
            {
                return std::launder(reinterpret_cast<const Element*>(bytes_));
            }

        private:
            /// @brief Counts the places there is room for; an array has one at least.
            static constexpr std::size_t K_ROOM = Count == 0 ? 1 : Count;

            alignas(Element) unsigned char bytes_[K_ROOM * sizeof(Element)];
    };
} // namespace SushiSYCL::Api
