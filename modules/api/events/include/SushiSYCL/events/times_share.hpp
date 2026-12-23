/**************************************************************************/
/* times_share.hpp                                                        */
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
 * @file times_share.hpp
 * @brief Declares a share of the times of a command.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <SushiSYCL/event_tickets/share.hpp>
#include <SushiSYCL/events/command_times_access.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the shares of the times of a command.
    struct TimesSharing
    {
            /// @brief Takes a share of @p times.
            static void retain(CommandTimes& times) noexcept
            {
                retain_times(times);
            }

            /// @brief Gives a share of @p times back.
            static void release(CommandTimes& times) noexcept
            {
                release_times(times);
            }
    };

    /// @brief Keeps the times of a command alive, or holds none, as for a queue without times.
    using TimesShare = Share<CommandTimes, TimesSharing>;
} // namespace SushiSYCL::Api
