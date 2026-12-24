/**************************************************************************/
/* same_call.hpp                                                          */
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
 * @file same_call.hpp
 * @brief Compares a function the project looks up with the function of a vendor's header.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/dynamic_library/named_function.hpp>

/// @brief Says whether a value of each type is handed over alike: both by address, or both in as
/// many bytes.
template <typename Own, typename Theirs>
inline constexpr bool K_SAME_ARGUMENT =
    sizeof(Own) == sizeof(Theirs) && std::is_pointer_v<Own> == std::is_pointer_v<Theirs>;

/// @brief Says whether a call through @p Own hands over what @p Theirs takes; by default not.
template <typename Own, typename Theirs>
struct SameCall : std::false_type
{
};

/// @brief Compares functions with as many parameters each.
template <typename Answer, typename... Own, typename TheirAnswer, typename... Theirs>
    requires(sizeof...(Own) == sizeof...(Theirs))
struct SameCall<SushiSYCL::NamedFunction<Answer(Own...)>, TheirAnswer (*)(Theirs...)>
    : std::bool_constant<sizeof(Answer) == sizeof(TheirAnswer) &&
                         (K_SAME_ARGUMENT<Own, Theirs> && ...)>
{
};
