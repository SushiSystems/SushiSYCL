/**************************************************************************/
/* held_accesses.hpp                                                      */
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
 * @file held_accesses.hpp
 * @brief Holds the buffers of a command until the queue has it.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <SushiSYCL/buffers/access_list.hpp>
#include <SushiSYCL/buffers/shared_buffer_access.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/queues/queue_commands.hpp>

namespace SushiSYCL::Api
{
    /// @brief Orders a command among those that use the same buffers.
    class HeldAccesses final
    {
        public:
            /// @brief Puts the command @p commands will give behind what the accesses of @p list wait
            /// for, and brings their data; both outlive this.
            HeldAccesses(SharedQueue& queue, const AccessList& list, QueueCommands& commands)
                : commands_(commands)
            {
                if (!list.accesses().empty())
                {
                    Dependencies all;
                    require(begin_command_accesses(queue, list.accesses().data(),
                                                   list.accesses().size(), commands.dependencies(),
                                                   held_, all),
                            "the accessors of a command");
                    commands.start_behind(all);
                }
            }

            HeldAccesses(const HeldAccesses&) = delete;
            HeldAccesses& operator=(const HeldAccesses&) = delete;
            HeldAccesses(HeldAccesses&&) = delete;
            HeldAccesses& operator=(HeldAccesses&&) = delete;

            /// @brief Tells the buffers of the command, if the queue has got one.
            ~HeldAccesses()
            {
                if (held_ != nullptr)
                {
                    end_command_accesses(held_, commands_.command());
                }
            }

        private:
            QueueCommands& commands_;
            CommandAccesses* held_ = nullptr;
    };
} // namespace SushiSYCL::Api
