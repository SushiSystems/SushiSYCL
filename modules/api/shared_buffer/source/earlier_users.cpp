/**************************************************************************/
/* earlier_users.cpp                                                      */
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
 * @file earlier_users.cpp
 * @brief Keeps the latest user of each lane.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#include <SushiSYCL/shared_buffer/earlier_users.hpp>

#include <algorithm>

namespace SushiSYCL::Api
{
    void EarlierUsers::add(const AccessUser& user)
    {
        const auto related =
            std::ranges::find_if(users_,
                                 [&user](const AccessUser& other)
                                 {
                                     return user.replaces(other) || other.replaces(user);
                                 });
        if (related == users_.end())
        {
            users_.push_back(user);
        }
        else if (user.replaces(*related))
        {
            *related = user;
        }
    }

    const Dependencies& EarlierUsers::list_with(const Dependencies& others)
    {
        events_.assign(others.events, others.events + others.count);
        marks_.marks.clear();
        for (const AccessUser& user : users_)
        {
            user.list(events_, marks_);
        }
        list_ = {events_.data(), events_.size(), &marks_};
        return list_;
    }

    Status EarlierUsers::wait_for_data() const
    {
        const bool waits_for_itself =
            std::ranges::any_of(users_,
                                [](const AccessUser& user)
                                {
                                    return user.wait_for_data() == Status::SelfWait;
                                });
        return waits_for_itself ? Status::SelfWait : Status::Ok;
    }
} // namespace SushiSYCL::Api
