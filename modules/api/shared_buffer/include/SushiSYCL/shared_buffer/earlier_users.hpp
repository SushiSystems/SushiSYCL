/**************************************************************************/
/* earlier_users.hpp                                                      */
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
 * @file earlier_users.hpp
 * @brief Collects whom a command or a host access has to wait for.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/shared_buffer/access_user.hpp>
#include <SushiSYCL/shared_queue/mark_list.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Collects those who must be done before a command or an access of the host.
    class EarlierUsers final
    {
        public:
            EarlierUsers() = default;
            EarlierUsers(const EarlierUsers&) = delete;
            EarlierUsers& operator=(const EarlierUsers&) = delete;
            EarlierUsers(EarlierUsers&&) = delete;
            EarlierUsers& operator=(EarlierUsers&&) = delete;
            ~EarlierUsers() = default;

            /// @brief Adds @p user, unless a wait for another one covers it.
            void add(const AccessUser& user);

            /// @brief Returns those collected so far and the commands of @p others.
            /// @return A list that is valid until the next call.
            [[nodiscard]] const Dependencies& list_with(const Dependencies& others);

            /// @brief Blocks the calling thread until the data of all of them is there.
            /// @return `Status::SelfWait` when one of them is behind the host task that calls.
            [[nodiscard]] Status wait_for_data() const;

        private:
            std::vector<AccessUser> users_;
            std::vector<EventReference> events_;
            MarkList marks_;
            Dependencies list_;
    };
} // namespace SushiSYCL::Api
