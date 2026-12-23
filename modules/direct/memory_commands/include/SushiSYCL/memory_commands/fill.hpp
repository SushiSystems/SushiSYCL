/**************************************************************************/
/* fill.hpp                                                               */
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
 * @file fill.hpp
 * @brief Declares the command that writes one value over and over.
 * @author Mustafa Garip
 * @see modules/direct/memory_commands/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/may_copy_bytes.hpp>
#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/launch_shapes/index64.hpp>
#include <SushiSYCL/launch_shapes/range64.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL
{
    /// @brief Writes one value to each element of an array.
    template <typename Value>
    struct FillKernel
    {
            Value* destination; /**< Points to the first element. */
            Value value;        /**< Holds the value. */

            /// @brief Writes the element at @p index.
            void operator()(Index64<1> index) const
            {
                destination[index] = value;
            }
    };

    /// @brief Says whether the backends' own set command can write a @p Value.
    template <typename Value>
    inline constexpr bool is_set_element_v =
        (sizeof(Value) == 1 || sizeof(Value) == 2 || sizeof(Value) == 4) &&
        alignof(Value) == sizeof(Value);

    /// @brief Returns the bytes of @p value as an element; every target is little-endian.
    template <typename Value>
    [[nodiscard]] SetElement set_element_of(const Value& value) noexcept
    {
        const auto* const bytes = reinterpret_cast<const unsigned char*>(&value);
        SetElement element;
        element.size = static_cast<std::uint32_t>(sizeof(Value));
        for (std::uint32_t position = 0; position < element.size; ++position)
        {
            element.bits |= std::uint32_t{bytes[position]} << (8 * position);
        }
        return element;
    }

    /**
     * @brief Writes @p value to @p count elements from @p destination on, as one command.
     *
     * A value of 1, 2 or 4 bytes becomes a set of the backend, any other one a kernel, so that call
     * needs a source compiled by `sushisycl++`.
     */
    template <typename Commands, typename Value>
    Status fill(Commands& commands, Value* destination, const Value& value, std::size_t count)
    {
        static_assert(is_commands_v<Commands>, "The first argument of a fill takes commands.");
        static_assert(may_copy_bytes_v<Value>, "A fill copies the bytes of a value.");
        if constexpr (is_set_element_v<Value>)
        {
            return commands.set(destination, set_element_of(value), count);
        }
        else
        {
            return launch(commands, Range64<1>(count), FillKernel<Value>{destination, value});
        }
    }
} // namespace SushiSYCL
