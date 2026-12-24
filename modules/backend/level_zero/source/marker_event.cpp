/**************************************************************************/
/* marker_event.cpp                                                       */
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
 * @file marker_event.cpp
 * @brief Records a marker in a new event each time and waits for the last.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "marker_event.hpp"

#include <utility>

#include <SushiSYCL/level_zero/level_zero_status.hpp>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    MarkerEvent::MarkerEvent(const LevelZeroApi& api, EventPool& pool,
                             Runtime::MarkerTiming timing) noexcept
        : api_(api), pool_(pool), timing_(timing)
    {
    }

    Status MarkerEvent::record(CommandStream& stream)
    {
        Result<std::shared_ptr<EventUse>> use = pool_.take();
        if (!use)
        {
            return use.status();
        }
        const Status status = stream.signal(*use.value(), timing_);
        if (status == Status::Ok)
        {
            use_ = std::move(use.value());
        }
        return status;
    }

    Status MarkerEvent::hold(CommandStream& stream, const EventPool& pool) const
    {
        const Result<bool> reached = is_reached();
        if (!reached)
        {
            return reached.status();
        }
        if (reached.value())
        {
            return Status::Ok;
        }
        // A driver's list cannot wait for an event of another driver, so the host does.
        return &pool_ == &pool ? stream.wait_for(use_) : wait();
    }

    Result<bool> MarkerEvent::is_reached() const
    {
        if (use_ == nullptr)
        {
            return true;
        }
        const int error = api_.event_query(use_->event);
        if (error == 0 || error == K_NOT_READY)
        {
            return error == 0;
        }
        return checked(api_.event_query.name(), error);
    }

    Status MarkerEvent::wait() const
    {
        return use_ == nullptr ? Status::Ok
                               : call(api_.event_synchronize, use_->event, K_NO_TIME_LIMIT);
    }

    std::uint64_t MarkerEvent::ticks() const noexcept
    {
        return *use_->ticks;
    }
} // namespace SushiSYCL::LevelZeroBackend
