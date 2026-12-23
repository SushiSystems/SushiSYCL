/**************************************************************************/
/* each_element.hpp                                                       */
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
 * @file each_element.hpp
 * @brief Applies a function to the elements of several operands.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Gives one value at every place.
    template <typename Element>
    struct Repeated
    {
            Element value; /**< Is given at every place. */

            /// @brief Returns the value.
            template <typename Index>
            [[nodiscard]] constexpr const Element& operator[](Index) const noexcept
            {
                return value;
            }
    };

    /**
     * @brief Returns the results of @p function for the elements at each place.
     *
     * @tparam Result A `vec` or `marray` of the results.
     * @param operands Give an element for each place.
     */
    template <typename Result, typename Function, typename... Operands>
    [[nodiscard]] constexpr Result each_element(const Function& function,
                                                const Operands&... operands) noexcept
    {
        Result result{};
        for (typename ElementTraits<Result>::Index index = 0;
             index < ElementTraits<Result>::K_COUNT; ++index)
        {
            result[index] = static_cast<GroupElement<Result>>(function(operands[index]...));
        }
        return result;
    }

    /**
     * @brief Returns @p operand as something with an element at each place of a @p Group.
     *
     * What holds or shows such elements stays as it is, and a value is given at every place.
     */
    template <typename Group, typename Operand>
    [[nodiscard]] constexpr decltype(auto) elements_like(const Operand& operand) noexcept
    {
        if constexpr (std::is_same_v<GroupOf<Operand>, Group>)
        {
            return (operand);
        }
        else if constexpr (std::is_convertible_v<const Operand&, GroupElement<Group>>)
        {
            return Repeated<GroupElement<Group>>{static_cast<GroupElement<Group>>(operand)};
        }
        else
        {
            return static_cast<Group>(operand);
        }
    }
} // namespace SushiSYCL::Api
