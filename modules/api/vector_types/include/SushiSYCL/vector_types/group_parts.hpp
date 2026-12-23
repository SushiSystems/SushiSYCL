/**************************************************************************/
/* group_parts.hpp                                                        */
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
 * @file group_parts.hpp
 * @brief Fills a vector or a math array from values and smaller ones.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the elements that a @p Part gives to a @p Group; 0 if it gives none.
    template <typename Group, typename Part>
    [[nodiscard]] constexpr typename ElementTraits<Group>::Index count_part() noexcept
    {
        using Traits = ElementTraits<Group>;
        using Index = typename Traits::Index;
        if constexpr (is_group_v<Part>)
        {
            constexpr auto K_COUNT = static_cast<Index>(ElementTraits<Part>::K_COUNT);
            if (std::is_same_v<GroupOf<Part>, typename Traits::template Resize<K_COUNT>>)
            {
                return K_COUNT;
            }
        }
        return std::is_convertible_v<const Part&, GroupElement<Group>> ? Index{1} : Index{0};
    }

    /// @brief Says whether several parts give a @p Group exactly its elements.
    template <typename Group, typename... Parts>
    inline constexpr bool
        are_parts_v = sizeof...(Parts) > 1 && ((count_part<Group, Parts>() > 0) && ...) &&
                      (count_part<Group, Parts>() + ... + 0) == ElementTraits<Group>::K_COUNT;

    /// @brief Writes the elements of @p part to @p group from the place @p next on.
    /// @return The place after them.
    template <typename Group, typename Part>
    constexpr typename ElementTraits<Group>::Index
    append_part(Group& group, typename ElementTraits<Group>::Index next, const Part& part) noexcept
    {
        if constexpr (is_group_v<Part>)
        {
            for (typename ElementTraits<Part>::Index index = 0;
                 index < ElementTraits<Part>::K_COUNT; ++index)
            {
                group[next++] = static_cast<GroupElement<Group>>(part[index]);
            }
        }
        else
        {
            group[next++] = static_cast<GroupElement<Group>>(part);
        }
        return next;
    }

    /// @brief Writes the elements of all @p parts to @p group, one part after the other.
    template <typename Group, typename... Parts>
    constexpr void fill_from_parts(Group& group, const Parts&... parts) noexcept
    {
        typename ElementTraits<Group>::Index next = 0;
        ((next = append_part(group, next, parts)), ...);
    }
} // namespace SushiSYCL::Api
