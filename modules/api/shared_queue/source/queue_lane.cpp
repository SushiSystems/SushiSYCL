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

#include <algorithm>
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

    Result<std::optional<Runtime::Mark>> QueueLane::mark_behind(std::uint64_t sequence)
    {
        if (sequence <= queue_->completed() && queue_->status() == Status::Ok)
        {
            return std::optional<Runtime::Mark>();
        }
        if (const Runtime::Mark* const kept = nearest_mark(sequence))
        {
            return std::optional(*kept);
        }
        const Result<Runtime::Mark> made = queue_->mark();
        if (made)
        {
            marks_[next_mark_] = made.value();
            next_mark_ = (next_mark_ + 1) % K_MARKS;
            return std::optional(made.value());
        }
        if (queue_->is_held())
        {
            return made.status();
        }
        SY_LOG_WARN(K_SHARED_QUEUE_LOG_CATEGORY,
                    "a queue cannot mark a command: {}; the calling thread waits for every command "
                    "of the lane",
                    status_name(made.status()));
        static_cast<void>(queue_->wait_until_idle());
        return std::optional<Runtime::Mark>();
    }

    Status QueueLane::put_behind(const Runtime::Mark& mark)
    {
        if (!mark.is_issued())
        {
            if (const Status sealed = seal(); sealed != Status::Ok)
            {
                return sealed;
            }
            waits_for_barriers_alone_ = false;
        }
        queue_->after(mark);
        return Status::Ok;
    }

    Status QueueLane::put_behind_barrier(std::uint64_t barrier,
                                         const std::optional<Runtime::Mark>& end)
    {
        const bool was_open = is_open();
        if (const Status put = end ? put_behind(*end) : Status::Ok; put != Status::Ok)
        {
            return put;
        }
        barrier_ = barrier;
        waits_for_barriers_alone_ = was_open;
        return Status::Ok;
    }

    void QueueLane::note_barrier(std::uint64_t barrier) noexcept
    {
        barrier_ = barrier;
        waits_for_barriers_alone_ = true;
    }

    std::uint64_t QueueLane::barrier() const noexcept
    {
        return barrier_;
    }

    bool QueueLane::is_open() const noexcept
    {
        return waits_for_barriers_alone_ || !queue_->is_held();
    }

    const Runtime::Mark* QueueLane::nearest_mark(std::uint64_t sequence) const noexcept
    {
        const Runtime::Mark* nearest = nullptr;
        const auto consider = [sequence, &nearest](const Runtime::Mark& mark)
        {
            if (mark.sequence() >= sequence &&
                (nearest == nullptr || mark.sequence() < nearest->sequence()))
            {
                nearest = &mark;
            }
        };
        const bool is_clear = queue_->status() == Status::Ok;
        for (const std::optional<Runtime::Mark>& mark : marks_)
        {
            if (mark && !(is_clear && mark->status() != Status::Ok))
            {
                consider(*mark);
            }
        }
        std::ranges::for_each(seals_, consider);
        return nearest;
    }

    Status QueueLane::seal()
    {
        std::erase_if(seals_,
                      [this](const Runtime::Mark& mark)
                      {
                          return mark.sequence() <= queue_->completed();
                      });
        const Result<std::optional<Runtime::Mark>> last = mark_behind(queue_->issued());
        if (last && last.value())
        {
            seals_.push_back(*last.value());
        }
        return last.status();
    }
} // namespace SushiSYCL::Api
