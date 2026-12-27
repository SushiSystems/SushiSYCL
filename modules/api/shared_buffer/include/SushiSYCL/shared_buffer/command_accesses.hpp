/**************************************************************************/
/* command_accesses.hpp                                                   */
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
 * @file command_accesses.hpp
 * @brief Holds the buffers of a command while it is given to its queue.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <memory>
#include <mutex>
#include <span>
#include <vector>

#include <SushiSYCL/buffer_requests/buffer_access.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_buffer/earlier_users.hpp>
#include <SushiSYCL/shared_buffer/mutex_use.hpp>
#include <SushiSYCL/shared_buffer/shared_buffer.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Holds the locks of all buffers a command uses, from the search for its dependencies
     *        until the buffers know the command.
     *
     * So two commands that share buffers have the same order on all of them.
     */
    class CommandAccesses final
    {
        public:
            /**
             * @brief Locks the buffers of @p accesses, and before them the mutexes that guard their
             *        data, and brings the data for a command of @p queue.
             *
             * @param accesses Outlive the object, as do the buffers they name.
             * @param others Names what the command waits for beside them, for this call only.
             * @pre The calling thread holds the lock of no queue.
             */
            [[nodiscard]] static Result<std::unique_ptr<CommandAccesses>>
            begin(SharedQueue& queue, std::span<const BufferAccess> accesses,
                  const Dependencies& others);

            CommandAccesses(const CommandAccesses&) = delete;
            CommandAccesses& operator=(const CommandAccesses&) = delete;
            CommandAccesses(CommandAccesses&&) = delete;
            CommandAccesses& operator=(CommandAccesses&&) = delete;

            /// @brief Unlocks the buffers.
            ~CommandAccesses() = default;

            /// @brief Returns what the command has to wait for, valid while the object lives.
            [[nodiscard]] const Dependencies& dependencies() const noexcept;

            /// @brief Notes the command @p ticket in the buffers.
            void enter(const EventTicket& ticket);

        private:
            CommandAccesses(SharedQueue& queue, std::span<const BufferAccess> accesses);

            /// @brief Prepares every buffer for the command.
            [[nodiscard]] Status prepare(const Dependencies& others);

            SharedQueue& queue_;
            std::span<const BufferAccess> accesses_;
            EarlierUsers earlier_;
            Dependencies dependencies_;
            // Letting go of a user may run code of the program, so it follows the unlocking.
            std::vector<AccessUser> replaced_;
            std::vector<MutexUse> uses_;
            std::vector<std::unique_lock<SharedBuffer>> locks_;
    };
} // namespace SushiSYCL::Api
