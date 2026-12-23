/**************************************************************************/
/* command_period.hpp                                                     */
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
 * @file command_period.hpp
 * @brief Declares when a command was given, began and ended.
 * @author Mustafa Garip
 * @see modules/api/event_tickets/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Api
{
    /// @brief Says when a command was given, began and ended, in nanoseconds of the host's steady
    /// clock.
    struct CommandPeriod
    {
            std::uint64_t submitted = 0; /**< When the queue got the command. */
            std::uint64_t started = 0;   /**< When the commands before it had ended. */
            std::uint64_t ended = 0;     /**< When it had ended itself. */
    };
} // namespace SushiSYCL::Api
