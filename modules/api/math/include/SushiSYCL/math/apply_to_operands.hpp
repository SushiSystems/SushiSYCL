/**************************************************************************/
/* apply_to_operands.hpp                                                  */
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
 * @file apply_to_operands.hpp
 * @brief Computes a function of numbers for operands that hold one or several.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/atomics/address_space.hpp>
#include <SushiSYCL/memory_spaces/decorated.hpp>
#include <SushiSYCL/memory_spaces/multi_ptr_declaration.hpp>
#include <SushiSYCL/vector_types/each_element.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns @p operand as something with an element at every place.
    template <typename Operand>
    [[nodiscard]] constexpr decltype(auto) places_of(const Operand& operand) noexcept
    {
        if constexpr (is_group_v<Operand>)
        {
            return (operand);
        }
        else
        {
            return Repeated<Operand>{operand};
        }
    }

    /**
     * @brief Returns the result of @p function, at each place if @p Result has several.
     *
     * @param operands Hold a number each, or as many as @p Result; one number stands at every place.
     */
    template <typename Result, typename Function, typename... Operands>
    [[nodiscard]] constexpr Result apply_to_operands(const Function& function,
                                                     const Operands&... operands) noexcept
    {
        if constexpr (is_group_v<Result>)
        {
            return each_element<Result>(function, places_of(operands)...);
        }
        else
        {
            return static_cast<Result>(function(operands...));
        }
    }

    /// @brief Finds what a pointer that can be written through points to.
    template <typename Pointer>
    struct WrittenThrough
    {
            using Type = void;
    };

    /// @brief Is the case of a pointer of C++.
    template <typename Written>
    struct WrittenThrough<Written*>
    {
            using Type = Written;
    };

    /// @brief Is the case of a pointer that names its memory.
    template <typename Written, sycl::access::address_space Space,
              sycl::access::decorated IsDecorated>
    struct WrittenThrough<sycl::multi_ptr<Written, Space, IsDecorated>>
    {
            using Type = Written;
    };

    /// @brief Says whether @p Pointer points to a @p Written that is not const.
    template <typename Pointer, typename Written>
    inline constexpr bool is_output_v =
        std::is_same_v<typename WrittenThrough<Pointer>::Type, Written>;

    /**
     * @brief Returns the result of @p function and writes its second one through @p output.
     *
     * @tparam Result A number, or a group of as many as @p output points to.
     * @param function Takes the operands and a reference to its second result.
     */
    template <typename Result, typename Function, typename Pointer, typename... Operands>
    [[nodiscard]] constexpr Result apply_with_output(const Function& function,
                                                     const Pointer& output,
                                                     const Operands&... operands) noexcept
    {
        using Second = typename WrittenThrough<Pointer>::Type;
        Second second{};
        if constexpr (is_group_v<Result>)
        {
            Result result{};
            for (typename ElementTraits<Result>::Index index = 0;
                 index < ElementTraits<Result>::K_COUNT; ++index)
            {
                result[index] = function(operands[index]..., second[index]);
            }
            *output = second;
            return result;
        }
        else
        {
            const Result result = function(operands..., second);
            *output = second;
            return result;
        }
    }
} // namespace SushiSYCL::Api
