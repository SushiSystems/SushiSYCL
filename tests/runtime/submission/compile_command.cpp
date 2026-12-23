/**************************************************************************/
/* compile_command.cpp                                                    */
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
 * @file compile_command.cpp
 * @brief Checks at compile time what counts as a command.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/command.hpp>

#include <SushiSYCL/submission/stream_commands.hpp>

using namespace SushiSYCL::Runtime;

static_assert(Command<LaunchCommand>);
static_assert(Command<CopyCommand>);
static_assert(Command<StridedCopyCommand>);
static_assert(Command<SetCommand>);

namespace
{
    /// @brief Does not say whether it runs after a failure.
    struct Undecided
    {
            SushiSYCL::Status run(Stream& stream) const;
    };
} // namespace

static_assert(!Command<Undecided>);
static_assert(!Command<int>);

namespace
{
    /// @brief Cannot be given later.
    struct AtOnce
    {
            static constexpr bool K_RUNS_AFTER_FAILURE = false;

            SushiSYCL::Status run(Stream& stream) const;
    };
} // namespace

static_assert(Command<AtOnce>);
static_assert(!HoldableCommand<AtOnce>);
static_assert(HoldableCommand<LaunchCommand>);
static_assert(HoldableCommand<CopyCommand>);
static_assert(HoldableCommand<StridedCopyCommand>);
static_assert(HoldableCommand<SetCommand>);
