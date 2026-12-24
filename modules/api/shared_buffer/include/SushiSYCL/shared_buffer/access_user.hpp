/**************************************************************************/
/* access_user.hpp                                                        */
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
 * @file access_user.hpp
 * @brief Names a command or a host access that uses bytes of a buffer.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <variant>
#include <vector>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/shared_queue/drain_state.hpp>
#include <SushiSYCL/shared_queue/mark_list.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names a command of a queue, which it keeps alive, or an access of the host.
    class AccessUser final
    {
        public:
            /// @brief Names the command @p ticket of @p queue.
            AccessUser(SharedQueue& queue, const EventTicket& ticket) noexcept;

            /// @brief Names an access of the host that has its data from @p begun on and lasts
            /// until @p ended.
            AccessUser(const Runtime::Mark& begun, const Runtime::Mark& ended) noexcept;

            // A standard library need not say that the copy of a variant never throws.
            AccessUser(const AccessUser& other) noexcept = default;
            AccessUser(AccessUser&& other) noexcept = default;
            AccessUser& operator=(const AccessUser& other) noexcept = default;
            AccessUser& operator=(AccessUser&& other) noexcept = default;
            ~AccessUser() = default;

            /// @brief Returns whether whoever waits for this one waits for @p earlier too.
            [[nodiscard]] bool replaces(const AccessUser& earlier) const noexcept;

            /// @brief Returns whether it has ended, or its device answers no longer.
            [[nodiscard]] bool has_ended() const;

            /// @brief Returns how far its device is with it; an access of the host is held until it
            /// ends.
            [[nodiscard]] DrainState drain_state() const;

            /// @brief Blocks the calling thread until the data of the command, or for the access,
            /// is there; an access of the host is not waited for to its end.
            /// @return `Status::SelfWait` at once for a command behind the host task that calls.
            [[nodiscard]] Status wait_for_data() const;

            /// @brief Adds it to those another command starts behind.
            void list(std::vector<EventReference>& events, MarkList& marks) const;

            /// @brief Returns the queue of the command, or null for an access of the host.
            [[nodiscard]] SharedQueue* queue() const noexcept;

        private:
            /// @brief Names a command and holds a share of its queue.
            class Command final
            {
                public:
                    /// @brief Takes a share of @p queue.
                    Command(SharedQueue& queue, const EventTicket& ticket) noexcept;

                    Command(const Command& other) noexcept;
                    Command(Command&& other) noexcept;
                    Command& operator=(Command other) noexcept;
                    ~Command();

                    /// @brief Returns the names of the command and its queue.
                    [[nodiscard]] const EventReference& name() const noexcept;

                private:
                    EventReference name_;
            };

            /// @brief Holds the two points of an access of the host.
            struct HostUse
            {
                    Runtime::Mark begun; /**< Is reached once the data is there. */
                    Runtime::Mark ended; /**< Is reached at the end of the access. */
            };

            std::variant<Command, HostUse> use_;
    };
} // namespace SushiSYCL::Api
