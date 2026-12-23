/**************************************************************************/
/* command.hpp                                                            */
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
 * @file command.hpp
 * @brief Declares what a queue asks of a command.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#pragma once

#include <concepts>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Runtime
{
    /**
     * @brief Gives one command to a stream through `run`.
     *
     * `K_RUNS_AFTER_FAILURE` says whether a queue still gives it once an earlier command has failed.
     */
    template <typename T>
    concept Command = requires(const T& command, Stream& stream)
    {
        {
            command.run(stream)
        } -> std::same_as<Status>;
        {
            T::K_RUNS_AFTER_FAILURE
        } -> std::convertible_to<bool>;
    };

    /// @brief Is a command that can also be given later: `held` returns one that owns what it needs.
    template <typename T>
    concept HoldableCommand = Command<T> && requires(const T& command)
    {
        {
            command.held()
        } -> Command;
    };
} // namespace SushiSYCL::Runtime
