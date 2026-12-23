/**************************************************************************/
/* command_times_access.cpp                                               */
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
 * @file command_times_access.cpp
 * @brief Implements the exported functions that read when a command ran.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#include <SushiSYCL/events/command_times_access.hpp>

#include <SushiSYCL/library_boundary/at_boundary.hpp>
#include <SushiSYCL/shared_queue/command_times.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    void retain_times(CommandTimes& times) noexcept
    {
        times.retain();
    }

    void release_times(CommandTimes& times) noexcept
    {
        times.release();
    }

    Status read_times(const CommandTimes& times, CommandPeriod& period) noexcept
    {
        return at_boundary("the times of a command",
                           [&]
                           {
                               const Result<CommandPeriod> read = times.read();
                               if (read)
                               {
                                   period = read.value();
                               }
                               return read.status();
                           });
    }
} // namespace SushiSYCL::Api
