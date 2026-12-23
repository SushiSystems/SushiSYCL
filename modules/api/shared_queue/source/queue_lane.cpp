/**************************************************************************/
/* queue_lane.cpp                                                         */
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
 * @file queue_lane.cpp
 * @brief Finds and makes the marks behind the commands of a lane.
 * @author Mustafa Garip
 */

#include <SushiSYCL/shared_queue/queue_lane.hpp>

#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "shared_queue_log_category.hpp"

namespace SushiSYCL::Api
{
    QueueLane::QueueLane(std::unique_ptr<Runtime::InOrderQueue> queue) noexcept
        : queue_(std::move(queue))
    {
    }

    Runtime::InOrderQueue& QueueLane::queue() noexcept
    {
        return *queue_;
    }

    std::optional<Runtime::Mark> QueueLane::mark_behind(std::uint64_t sequence)
    {
        if (sequence <= queue_->completed() && queue_->status() == Status::Ok)
        {
            return std::nullopt;
        }
        const std::optional<Runtime::Mark>* nearest = nullptr;
        for (const std::optional<Runtime::Mark>& mark : marks_)
        {
            if (mark && mark->sequence() >= sequence &&
                (nearest == nullptr || mark->sequence() < (*nearest)->sequence()))
            {
                nearest = &mark;
            }
        }
        if (nearest != nullptr)
        {
            return *nearest;
        }
        const Result<Runtime::Mark> made = queue_->mark();
        if (!made)
        {
            SY_LOG_WARN(K_SHARED_QUEUE_LOG_CATEGORY,
                        "a queue cannot mark a command: {}; the calling thread waits for every "
                        "command of the lane",
                        status_name(made.status()));
            static_cast<void>(queue_->wait_until_idle());
            return std::nullopt;
        }
        marks_[next_mark_] = made.value();
        next_mark_ = (next_mark_ + 1) % K_MARKS;
        return made.value();
    }

    Status QueueLane::take_failure()
    {
        return queue_->settle() == Status::Ok ? Status::Ok : queue_->finish();
    }
} // namespace SushiSYCL::Api
