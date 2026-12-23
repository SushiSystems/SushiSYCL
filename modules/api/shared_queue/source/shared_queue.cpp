/**************************************************************************/
/* shared_queue.cpp                                                       */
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
 * @file shared_queue.cpp
 * @brief Defines the order, the waits and the failures of the queue behind `sycl::queue`.
 * @author Mustafa Garip
 */

#include <SushiSYCL/shared_queue/shared_queue.hpp>

#include <algorithm>
#include <memory>
#include <optional>
#include <span>
#include <utility>

#include <SushiSYCL/backend_interface/marker.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_queue/retired_queues.hpp>
#include <SushiSYCL/status/status_name.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>

#include "shared_queue_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the events of @p dependencies.
        std::span<const EventReference> events_of(const Dependencies& dependencies) noexcept
        {
            return {dependencies.events, dependencies.count};
        }
    } // namespace

    Result<SharedQueue*> SharedQueue::create(const QueueDevice& device, QueueOrder order,
                                             const QueueCallbacks& callbacks,
                                             RetiredQueues& retired)
    {
        const std::size_t count = order == QueueOrder::InOrder ? 1 : K_LANES;
        std::vector<QueueLane> lanes;
        lanes.reserve(count);
        while (lanes.size() < count)
        {
            Result<std::unique_ptr<Runtime::InOrderQueue>> queue = Runtime::InOrderQueue::create(
                *device.context, device.backend, Runtime::MarkerTiming::Untimed);
            if (!queue)
            {
                return queue.status();
            }
            lanes.emplace_back(std::move(queue).value());
        }
        return new SharedQueue(device, callbacks, retired, std::move(lanes));
    }

    SharedQueue::SharedQueue(const QueueDevice& device, const QueueCallbacks& callbacks,
                             RetiredQueues& retired, std::vector<QueueLane> lanes)
        : device_(device), callbacks_(callbacks), retired_(retired), lanes_(std::move(lanes))
    {
        scratches_.reserve(lanes_.size());
        for (QueueLane& lane : lanes_)
        {
            scratches_.emplace_back(*device.heap, lane.queue());
        }
    }

    SharedQueue::~SharedQueue()
    {
        for (QueueLane& lane : lanes_)
        {
            if (const Status failure = lane.queue().finish(); failure != Status::Ok)
            {
                failures_.push_back(failure);
            }
        }
        for (const Status failure : failures_)
        {
            SY_LOG_ERROR(K_SHARED_QUEUE_LOG_CATEGORY,
                         "a command of a queue failed: {}; the queue ends without anyone having "
                         "asked for the failure",
                         status_name(failure));
        }
        callbacks_.destroy(callbacks_.data);
    }

    void SharedQueue::retain() noexcept
    {
        shares_.fetch_add(1, std::memory_order_relaxed);
    }

    void SharedQueue::release() noexcept
    {
        if (shares_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            retired_.retire(std::unique_ptr<SharedQueue>(this));
        }
    }

    const QueueDevice& SharedQueue::device() const noexcept
    {
        return device_;
    }

    const QueueCallbacks& SharedQueue::callbacks() const noexcept
    {
        return callbacks_;
    }

    void SharedQueue::wait(const EventTicket& ticket)
    {
        if (const std::optional<Runtime::Mark> mark = mark_behind(ticket))
        {
            static_cast<void>(mark->wait());
        }
        const std::scoped_lock lock(mutex_);
        gather(lanes_[ticket.lane]);
    }

    void SharedQueue::wait_for_all()
    {
        for (const Runtime::Mark& mark : marks_of_all())
        {
            static_cast<void>(mark.wait());
        }
        const std::scoped_lock lock(mutex_);
        std::ranges::for_each(lanes_,
                              [this](QueueLane& lane)
                              {
                                  gather(lane);
                              });
    }

    Result<bool> SharedQueue::has_ended(const EventTicket& ticket)
    {
        const std::optional<Runtime::Mark> mark = mark_behind(ticket);
        return mark ? mark->is_reached() : true;
    }

    bool SharedQueue::has_drained()
    {
        const std::scoped_lock lock(mutex_);
        return std::ranges::all_of(lanes_,
                                   [](QueueLane& lane)
                                   {
                                       const std::optional<Runtime::Mark> mark =
                                           lane.mark_behind(lane.queue().issued());
                                       const Result<bool> reached =
                                           mark ? mark->is_reached() : true;
                                       return !reached || reached.value();
                                   });
    }

    std::size_t SharedQueue::take_failures(Status* failures, std::size_t capacity)
    {
        const std::scoped_lock lock(mutex_);
        std::ranges::for_each(lanes_,
                              [this](QueueLane& lane)
                              {
                                  gather(lane);
                              });
        const std::size_t count = std::min(capacity, failures_.size());
        std::copy_n(failures_.begin(), count, failures);
        failures_.erase(failures_.begin(), failures_.begin() + static_cast<std::ptrdiff_t>(count));
        return count;
    }

    std::vector<Runtime::Mark> SharedQueue::marks_of_others(const Dependencies& dependencies)
    {
        std::vector<Runtime::Mark> marks;
        for (const EventReference& event : events_of(dependencies))
        {
            if (event.queue == nullptr || event.queue == this)
            {
                continue;
            }
            if (std::optional<Runtime::Mark> mark = event.queue->mark_behind(event.ticket))
            {
                marks.push_back(*std::move(mark));
            }
        }
        return marks;
    }

    std::uint32_t SharedQueue::lane_behind(const Dependencies& dependencies,
                                           const std::vector<Runtime::Mark>& foreign)
    {
        const EventTicket* newest = nullptr;
        for (const EventReference& event : events_of(dependencies))
        {
            if (event.queue == this &&
                (newest == nullptr || event.ticket.submission > newest->submission))
            {
                newest = &event.ticket;
            }
        }
        std::uint32_t position = 0;
        if (newest != nullptr)
        {
            position = newest->lane;
        }
        else if (lanes_.size() > 1)
        {
            position = next_lane_;
            next_lane_ = (next_lane_ + 1) % static_cast<std::uint32_t>(lanes_.size());
        }
        Runtime::InOrderQueue& queue = lanes_[position].queue();
        for (const EventReference& event : events_of(dependencies))
        {
            if (event.queue != this || event.ticket.lane == position)
            {
                continue;
            }
            if (const std::optional<Runtime::Mark> mark =
                    lanes_[event.ticket.lane].mark_behind(event.ticket.sequence))
            {
                queue.after(*mark);
            }
        }
        std::ranges::for_each(foreign,
                              [&queue](const Runtime::Mark& mark)
                              {
                                  queue.after(mark);
                              });
        return position;
    }

    std::optional<Runtime::Mark> SharedQueue::mark_behind(const EventTicket& ticket)
    {
        const std::scoped_lock lock(mutex_);
        return lanes_[ticket.lane].mark_behind(ticket.sequence);
    }

    std::vector<Runtime::Mark> SharedQueue::marks_of_all()
    {
        std::vector<Runtime::Mark> marks;
        const std::scoped_lock lock(mutex_);
        for (QueueLane& lane : lanes_)
        {
            if (std::optional<Runtime::Mark> mark = lane.mark_behind(lane.queue().issued()))
            {
                marks.push_back(*std::move(mark));
            }
        }
        return marks;
    }

    void SharedQueue::gather(QueueLane& lane)
    {
        if (const Status failure = lane.take_failure(); failure != Status::Ok)
        {
            failures_.push_back(failure);
        }
    }
} // namespace SushiSYCL::Api
