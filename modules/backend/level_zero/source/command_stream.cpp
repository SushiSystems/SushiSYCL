/**************************************************************************/
/* command_stream.cpp                                                     */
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
 * @file command_stream.cpp
 * @brief Gives waits and signals to a command list and keeps the events it waits for.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "command_stream.hpp"

#include <new>
#include <utility>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    CommandStream::CommandStream(const LevelZeroApi& api, EventPool& events, void* list) noexcept
        : api_(api), events_(events), list_(list)
    {
    }

    CommandStream::~CommandStream()
    {
        static_cast<void>(checked("zeCommandListDestroy", api_.list_destroy(list_)));
    }

    void* CommandStream::list() const noexcept
    {
        return list_;
    }

    Status CommandStream::wait_for(std::shared_ptr<EventUse> use)
    {
        if (waits_.size() >= K_MOST_WAITS)
        {
            const Status status = let_go();
            if (status != Status::Ok)
            {
                return status;
            }
        }
        try
        {
            waits_.reserve(K_MOST_WAITS);
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        const Status status = checked("zeCommandListAppendWaitOnEvents",
                                      api_.list_wait_on_events(list_, 1, &use->event));
        if (status == Status::Ok)
        {
            waits_.push_back(std::move(use));
        }
        return status;
    }

    Status CommandStream::signal(EventUse& use, Runtime::MarkerTiming timing)
    {
        const Status status =
            timing == Runtime::MarkerTiming::Timed
                ? checked("zeCommandListAppendWriteGlobalTimestamp",
                          api_.list_write_timestamp(list_, use.ticks, use.event, 0, nullptr))
                : checked("zeCommandListAppendSignalEvent",
                          api_.list_signal_event(list_, use.event));
        return status == Status::Ok ? note_signal(use) : status;
    }

    Status CommandStream::run(void* list, EventUse& done)
    {
        const Status status =
            checked("zeCommandListImmediateAppendCommandListsExp",
                    api_.list_append_lists(list_, 1, &list, done.event, 0, nullptr));
        return status == Status::Ok ? note_signal(done) : status;
    }

    Status CommandStream::synchronise()
    {
        const Status status =
            checked("zeCommandListHostSynchronize", api_.list_synchronize(list_, K_NO_TIME_LIMIT));
        if (status == Status::Ok)
        {
            waits_.clear();
        }
        return status;
    }

    Status CommandStream::note_signal(EventUse& use)
    {
        use.is_given = true;
        return events_.end_waits(waits_, use);
    }

    Status CommandStream::let_go()
    {
        const Result<std::shared_ptr<EventUse>> own = events_.take();
        return own ? signal(*own.value(), Runtime::MarkerTiming::Untimed) : own.status();
    }
} // namespace SushiSYCL::LevelZeroBackend
