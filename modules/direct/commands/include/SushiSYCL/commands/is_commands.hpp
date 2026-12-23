/**************************************************************************/
/* is_commands.hpp                                                        */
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
 * @file is_commands.hpp
 * @brief Declares the contract of an object that takes commands.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL
{
    /// @brief Holds the element a set writes over and over; its size is 1, 2 or 4 bytes.
    struct SetElement
    {
            std::uint32_t bits = 0; /**< Holds the element in its lowest bytes. */
            std::uint32_t size = 1; /**< Counts the bytes of the element. */
    };

    /// @brief Is false for a type that takes no commands.
    template <typename Candidate, typename = void>
    struct IsCommands : std::false_type
    {
    };

    /// @brief Is true for a type with the calls `launch(request)` and `set(to, element, count)`.
    template <typename Candidate>
    struct IsCommands<Candidate,
                      std::void_t<decltype(declared_value<Candidate&>().launch(
                                      declared_value<const LaunchRequest&>())),
                                  decltype(declared_value<Candidate&>().set(
                                      declared_value<void*>(), declared_value<SetElement>(),
                                      declared_value<std::size_t>()))>>
        : std::bool_constant<
              std::is_same_v<decltype(declared_value<Candidate&>().launch(
                                 declared_value<const LaunchRequest&>())),
                             Status> &&
              std::is_same_v<decltype(declared_value<Candidate&>().set(
                                 declared_value<void*>(), declared_value<SetElement>(),
                                 declared_value<std::size_t>())),
                             Status>>
    {
    };

    /// @brief Says whether @p Candidate takes the commands the direct functions give.
    template <typename Candidate>
    inline constexpr bool is_commands_v = IsCommands<Candidate>::value;
} // namespace SushiSYCL
