/**************************************************************************/
/* is_launch_option.hpp                                                   */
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
 * @file is_launch_option.hpp
 * @brief Declares what an option of a launch has to be.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/commands/declared_value.hpp>
#include <SushiSYCL/commands/launch_request.hpp>

namespace SushiSYCL
{
    /// @brief Says whether @p Candidate changes one part of a launch.
    template <typename Candidate, typename = void>
    inline constexpr bool is_launch_option_v = false;

    /// @brief Asks for `apply_to(request)` with a `LaunchRequest&`.
    template <typename Candidate>
    inline constexpr bool is_launch_option_v<
        Candidate, std::void_t<decltype(declared_value<const Candidate&>().apply_to(
                       declared_value<LaunchRequest&>()))>> = true;
} // namespace SushiSYCL
