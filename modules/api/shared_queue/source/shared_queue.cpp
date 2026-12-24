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
#include <SushiSYCL/event_tickets/recorded_ticket.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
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

        /// @brief Returns whether one of @p dependencies is a command of a graph.
        bool names_a_graph(const Dependencies& dependencies) noexcept
        {
            return std::ranges::any_of(events_of(dependencies),
                                       [](const EventReference& event)
                                       {
                                           return is_recorded(event.ticket);
                                       });
        }

        /// @brief Logs that a command of a graph was used outside of it.
        /// @return `Status::GraphMisuse`.
        Status refuse_recorded()
        {
            SY_LOG_ERROR(
                K_SHARED_QUEUE_LOG_CATEGORY,
                "the event of a recorded command means nothing outside its graph; the call "
                "is refused");
            return Status::GraphMisuse;
        }
    } // namespace

    Result<SharedQueue*> SharedQueue::create(const QueueDevice& device, QueueSettings settings,
                                             const QueueCallbacks& callbacks,
                                             RetiredObjects& retired)
    {
        // The callbacks belong to the queue only once nothing can go wrong any more.
        const QueueCallbacks none{nullptr,
                                  [](void*)
                                  {

                                  },
                                  nullptr};
        std::unique_ptr<SharedQueue> queue(new SharedQueue(device, settings, none, retired));
        const std::size_t needed = queue->is_in_order() ? 1 : K_LANES;
        const std::size_t count = settings.only_records ? 0 : needed;
        while (queue->lanes_.size() < count)
        {
            if (const Status added = queue->add_lane(); added != Status::Ok)
            {
                return added;
            }
        }
        queue->callbacks_ = callbacks;
        return queue.release();
    }

    SharedQueue::SharedQueue(const QueueDevice& device, QueueSettings settings,
                             const QueueCallbacks& callbacks, RetiredObjects& retired) noexcept
        : device_(device), settings_(settings), callbacks_(callbacks), retired_(retired)
    {
    }

    SharedQueue::~SharedQueue()
    {
        std::vector<Runtime::Mark> tasks;
        host_tasks_.list(tasks);
        std::ranges::for_each(tasks,
                              [](const Runtime::Mark& task)
                              {
                                  static_cast<void>(task.wait());
                              });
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

    bool SharedQueue::is_in_order() const noexcept
    {
        return settings_.order == QueueOrder::InOrder;
    }

    bool SharedQueue::is_timed() const noexcept
    {
        return settings_.timing == Runtime::MarkerTiming::Timed;
    }

    Status SharedQueue::start_recording(std::shared_ptr<QueueRecorder> recorder)
    {
        const std::scoped_lock lock(mutex_);
        if (recorder_ != nullptr && recorder_ != recorder)
        {
            SY_LOG_ERROR(K_SHARED_QUEUE_LOG_CATEGORY,
                         "a queue that records into one graph cannot record into another; the call "
                         "is refused");
            return Status::GraphMisuse;
        }
        recorder_ = std::move(recorder);
        last_recorder_ = recorder_;
        is_recording_.store(true, std::memory_order_release);
        return Status::Ok;
    }

    Status SharedQueue::stop_recording(const QueueRecorder& recorder)
    {
        const std::scoped_lock lock(mutex_);
        if (recorder_ != nullptr && recorder_.get() != &recorder)
        {
            SY_LOG_ERROR(K_SHARED_QUEUE_LOG_CATEGORY,
                         "a queue records into another graph than the one that ends its recording; "
                         "the call is refused");
            return Status::GraphMisuse;
        }
        recorder_ = nullptr;
        is_recording_.store(false, std::memory_order_release);
        return Status::Ok;
    }

    std::shared_ptr<QueueRecorder> SharedQueue::recorder()
    {
        if (!is_recording_.load(std::memory_order_acquire))
        {
            return nullptr;
        }
        const std::scoped_lock lock(mutex_);
        return recorder_;
    }

    std::shared_ptr<QueueRecorder> SharedQueue::last_recorder()
    {
        const std::scoped_lock lock(mutex_);
        return last_recorder_.lock();
    }

    Status SharedQueue::run_on_host(Runtime::HostTasks& tasks, Runtime::HostWork work,
                                    const Dependencies& dependencies, EventTicket& ticket)
    {
        if (names_a_graph(dependencies))
        {
            return refuse_recorded();
        }
        std::vector<Runtime::Mark> behind;
        if (const Status listed = list_others(dependencies, behind); listed != Status::Ok)
        {
            return listed;
        }
        const std::scoped_lock lock(mutex_);
        // Everything an in-order queue has is a dependency, so its events need no marks.
        Status listed = is_in_order() ? list_all(std::nullopt, behind)
                                      : list_own(dependencies, std::nullopt, behind);
        if (listed == Status::Ok && barrier_.number != 0)
        {
            const EventReference barrier{this, barrier_.ticket};
            listed = list_own({&barrier, 1}, std::nullopt, behind);
        }
        if (listed != Status::Ok)
        {
            return listed;
        }
        const Result<Runtime::Mark> end = tasks.run(std::move(work), std::move(behind));
        if (!end)
        {
            return end.status();
        }
        if (!is_in_order())
        {
            host_tasks_.add(++submissions_, end.value());
            ticket = {submissions_, 0, EventTicket::K_BESIDE_THE_LANES};
            return Status::Ok;
        }
        const Status put = lanes_[0].put_behind(end.value());
        ticket = {++submissions_, lanes_[0].queue().issued(), 0};
        return put;
    }

    Result<std::optional<Runtime::Mark>> SharedQueue::end_of(const EventTicket& ticket)
    {
        const std::scoped_lock lock(mutex_);
        return mark_behind(ticket);
    }

    Status SharedQueue::wait(const EventTicket& ticket)
    {
        const Result<std::optional<Runtime::Mark>> end = end_of(ticket);
        if (!end)
        {
            return end.status();
        }
        const bool waits_for_itself = end.value() && end.value()->wait() == Status::SelfWait;
        return waits_for_itself ? Status::SelfWait : Status::Ok;
    }

    Status SharedQueue::wait_for_all()
    {
        if (is_recording_.load(std::memory_order_acquire))
        {
            SY_LOG_ERROR(K_SHARED_QUEUE_LOG_CATEGORY,
                         "a queue that records into a graph has nothing to wait for; the wait is "
                         "refused");
            return Status::GraphMisuse;
        }
        std::vector<Runtime::Mark> marks;
        {
            const std::scoped_lock lock(mutex_);
            if (const Status listed = list_all(std::nullopt, marks); listed != Status::Ok)
            {
                return listed;
            }
        }
        const bool waits_for_itself =
            std::ranges::any_of(marks,
                                [](const Runtime::Mark& mark)
                                {
                                    return mark.wait() == Status::SelfWait;
                                });
        return waits_for_itself ? Status::SelfWait : Status::Ok;
    }

    Result<bool> SharedQueue::has_ended(const EventTicket& ticket)
    {
        const Result<std::optional<Runtime::Mark>> end = end_of(ticket);
        if (!end)
        {
            return end.status();
        }
        return end.value() ? end.value()->is_reached() : true;
    }

    bool SharedQueue::has_drained()
    {
        const std::scoped_lock lock(mutex_);
        std::vector<Runtime::Mark> marks;
        if (list_all(std::nullopt, marks) != Status::Ok)
        {
            return false;
        }
        return std::ranges::all_of(marks,
                                   [](const Runtime::Mark& mark)
                                   {
                                       const Result<bool> reached = mark.is_reached();
                                       return !reached || reached.value();
                                   });
    }

    std::size_t SharedQueue::take_failures(Status* failures, std::size_t capacity)
    {
        const std::scoped_lock lock(mutex_);
        gather();
        const std::size_t count = std::min(capacity, failures_.size());
        std::copy_n(failures_.begin(), count, failures);
        failures_.erase(failures_.begin(), failures_.begin() + static_cast<std::ptrdiff_t>(count));
        return count;
    }

    Status SharedQueue::add_lane()
    {
        Result<std::unique_ptr<Runtime::InOrderQueue>> queue =
            Runtime::InOrderQueue::create(*device_.context, device_.backend, settings_.timing);
        if (!queue)
        {
            return queue.status();
        }
        scratches_.reserve(lanes_.size() + 1);
        lanes_.emplace_back(std::move(queue).value());
        scratches_.emplace_back(*device_.heap, lanes_.back().queue());
        return Status::Ok;
    }

    Status SharedQueue::list_others(const Dependencies& dependencies,
                                    std::vector<Runtime::Mark>& marks)
    {
        if (dependencies.marks != nullptr)
        {
            marks.insert(marks.end(), dependencies.marks->marks.begin(),
                         dependencies.marks->marks.end());
        }
        for (const EventReference& event : events_of(dependencies))
        {
            if (event.queue == nullptr || event.queue == this)
            {
                continue;
            }
            const std::scoped_lock lock(event.queue->mutex_);
            const Result<std::optional<Runtime::Mark>> mark =
                event.queue->mark_behind(event.ticket);
            if (!mark)
            {
                return mark.status();
            }
            if (mark.value())
            {
                marks.push_back(*mark.value());
            }
        }
        return Status::Ok;
    }

    Status SharedQueue::list_own(const Dependencies& dependencies,
                                 std::optional<std::uint32_t> left_out,
                                 std::vector<Runtime::Mark>& marks)
    {
        for (const EventReference& event : events_of(dependencies))
        {
            if (event.queue != this || event.ticket.lane == left_out)
            {
                continue;
            }
            const Result<std::optional<Runtime::Mark>> mark = mark_behind(event.ticket);
            if (!mark)
            {
                return mark.status();
            }
            if (mark.value())
            {
                marks.push_back(*mark.value());
            }
        }
        return Status::Ok;
    }

    Result<std::uint32_t> SharedQueue::lane_behind(Place place, const Dependencies& dependencies,
                                                   const std::vector<Runtime::Mark>& others)
    {
        const Result<std::uint32_t> lane =
            place == Place::InOrder ? 0U : loose_lane_for(place, dependencies);
        if (!lane)
        {
            return lane;
        }
        const bool is_behind_barrier = place != Place::InOrder && place != Place::Beside;
        if (const Status put = is_behind_barrier ? put_behind_barrier(lane.value()) : Status::Ok;
            put != Status::Ok)
        {
            return put;
        }
        std::vector<Runtime::Mark> marks;
        const Status listed = place == Place::FullBarrier
                                  ? list_all(lane.value(), marks)
                                  : list_own(dependencies, lane.value(), marks);
        if (listed != Status::Ok)
        {
            return listed;
        }
        marks.insert(marks.end(), others.begin(), others.end());
        for (const Runtime::Mark& mark : marks)
        {
            if (const Status put = lanes_[lane.value()].put_behind(mark); put != Status::Ok)
            {
                return put;
            }
        }
        return lane;
    }

    std::uint32_t SharedQueue::first_loose_lane() const noexcept
    {
        return is_in_order() ? 1 : 0;
    }

    Result<std::uint32_t> SharedQueue::loose_lane_for(Place place, const Dependencies& dependencies)
    {
        const EventTicket* newest = nullptr;
        for (const EventReference& event : events_of(dependencies))
        {
            const bool is_in_loose_lane = event.queue == this &&
                                          event.ticket.lane >= first_loose_lane() &&
                                          event.ticket.lane < lanes_.size();
            if (is_in_loose_lane &&
                (newest == nullptr || event.ticket.submission > newest->submission))
            {
                newest = &event.ticket;
            }
        }
        if (newest == nullptr)
        {
            return free_lane(place);
        }
        // Behind the last command of a held lane there is nothing to wait for but that command.
        QueueLane& lane = lanes_[newest->lane];
        return takes_loose(place, lane) || newest->sequence == lane.queue().issued()
                   ? newest->lane
                   : free_lane(place);
    }

    bool SharedQueue::takes_loose(Place place, QueueLane& lane) noexcept
    {
        return place == Place::Beside ? !lane.queue().is_held() : lane.is_open();
    }

    Status SharedQueue::put_behind_barrier(std::uint32_t lane)
    {
        if (lanes_[lane].barrier() == barrier_.number)
        {
            return Status::Ok;
        }
        const Result<std::optional<Runtime::Mark>> end = mark_behind(barrier_.ticket);
        return end ? lanes_[lane].put_behind_barrier(barrier_.number, end.value()) : end.status();
    }

    void SharedQueue::note_barrier(Place place, const EventTicket& ticket) noexcept
    {
        if (place == Place::Barrier || place == Place::FullBarrier)
        {
            barrier_ = {barrier_.number + 1, ticket};
            lanes_[ticket.lane].note_barrier(barrier_.number);
        }
    }

    Result<std::uint32_t> SharedQueue::free_lane(Place place)
    {
        const std::size_t in_turn = is_in_order() ? 0 : K_LANES;
        for (std::size_t tried = 0; tried < in_turn; ++tried)
        {
            const std::uint32_t position = next_lane_;
            next_lane_ = (next_lane_ + 1) % static_cast<std::uint32_t>(K_LANES);
            if (takes_loose(place, lanes_[position]))
            {
                return position;
            }
        }
        const std::size_t taken = std::max<std::size_t>(in_turn, first_loose_lane());
        const auto added =
            std::find_if(lanes_.begin() + static_cast<std::ptrdiff_t>(taken), lanes_.end(),
                         [place](QueueLane& lane)
                         {
                             return takes_loose(place, lane);
                         });
        const auto position = static_cast<std::uint32_t>(added - lanes_.begin());
        if (position == lanes_.size())
        {
            if (const Status made = add_lane(); made != Status::Ok)
            {
                return made;
            }
        }
        return position;
    }

    Result<std::optional<Runtime::Mark>> SharedQueue::mark_behind(const EventTicket& ticket)
    {
        if (is_recorded(ticket))
        {
            return refuse_recorded();
        }
        return ticket.lane == EventTicket::K_BESIDE_THE_LANES
                   ? host_tasks_.find(ticket.submission)
                   : lanes_[ticket.lane].mark_behind(ticket.sequence);
    }

    Status SharedQueue::list_all(std::optional<std::uint32_t> left_out,
                                 std::vector<Runtime::Mark>& marks)
    {
        for (std::uint32_t position = 0; position < lanes_.size(); ++position)
        {
            if (position == left_out)
            {
                continue;
            }
            QueueLane& lane = lanes_[position];
            const Result<std::optional<Runtime::Mark>> mark =
                lane.mark_behind(lane.queue().issued());
            if (!mark)
            {
                return mark.status();
            }
            if (mark.value())
            {
                marks.push_back(*mark.value());
            }
        }
        host_tasks_.list(marks);
        return Status::Ok;
    }

    void SharedQueue::gather()
    {
        for (QueueLane& lane : lanes_)
        {
            if (const Status failure = lane.queue().take_failure(); failure != Status::Ok)
            {
                failures_.push_back(failure);
            }
        }
        host_tasks_.take_ended(failures_);
    }
} // namespace SushiSYCL::Api
