/**************************************************************************/
/* given_command.hpp                                                      */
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
 * @file given_command.hpp
 * @brief Names a command and keeps its queue.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/shared_queue/kept_queue.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names a command of a queue and keeps the queue.
    struct GivenCommand
    {
            KeptQueue queue;    /**< Holds the queue, or nothing when there is no command. */
            EventTicket ticket; /**< Names the command. */

            /// @brief Returns the name, valid while the queue is kept.
            [[nodiscard]] EventReference name() const noexcept
            {
                return {queue.get(), ticket};
            }
    };
} // namespace SushiSYCL::Api
