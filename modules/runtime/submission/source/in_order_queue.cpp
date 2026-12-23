/**************************************************************************/
/* in_order_queue.cpp                                                     */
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
 * @file in_order_queue.cpp
 * @brief Keeps the order, the marks and the failures of a queue.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/in_order_queue.hpp>

#include <algorithm>
#include <exception>
#include <new>
#include <optional>
#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "mark_pool.hpp"
#include "self_wait.hpp"
#include "stream_mark_record.hpp"
#include "submission_log_category.hpp"

namespace SushiSYCL::Runtime
{
    Result<std::unique_ptr<InOrderQueue>>
    InOrderQueue::create(Context& context, std::uint32_t backend, MarkerTiming timing)
    {
        Result<std::unique_ptr<Stream>> stream = context.create_stream();
        if (!stream)
        {
            return stream.status();
        }
        try
        {
            return std::unique_ptr<InOrderQueue>(new InOrderQueue(
                std::move(stream).value(), std::make_shared<MarkPool>(context, backend, timing)));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    InOrderQueue::InOrderQueue(std::unique_ptr<Stream> stream, std::shared_ptr<MarkPool> marks)
        : marks_(std::move(marks)),
          stream_(std::move(stream)),
          held_(std::make_shared<HeldCommands>()),
          run_(std::make_shared<FailureCell>())
    {
    }

    InOrderQueue::~InOrderQueue()
    {
        if (wait_until_idle() == Status::SelfWait)
        {
            SY_LOG_FATAL(K_SUBMISSION_LOG_CATEGORY,
                         "a queue ends in a host task its commands wait for; the program ends");
            std::terminate();
        }
        run_->end();
    }

    Result<Mark> InOrderQueue::mark()
    {
        const Result<StreamMarkRecord*> taken = marks_->take();
        if (!taken)
        {
            return taken.status();
        }
        StreamMarkRecord& record = *taken.value();
        record.sequence = issued_;
        record.run = run_;
        record.pool = marks_;
        const Mark mark(record);
        if (is_held())
        {
            record.holder = held_;
            record.gate.close();
            try
            {
                if (held_->join({{},
                                 [this, &record]
                                 {
                                     record_held(record);
                                 },
                                 mark}))
                {
                    return mark;
                }
            }
            catch (const std::bad_alloc&)
            {
                record.gate.open();
                return Status::OutOfHostMemory;
            }
            record.gate.open();
        }
        const Status recorded = record.record_in(*stream_);
        if (recorded != Status::Ok)
        {
            return recorded;
        }
        return mark;
    }

    void InOrderQueue::after(const Mark& mark)
    {
        const MarkRecord& point = mark.record();
        if (point.belongs_to(*marks_))
        {
            return;
        }
        ++issued_;
        try
        {
            if (!point.has_passed())
            {
                remember(point);
            }
            if (mark.is_issued() && !is_held())
            {
                put_behind(mark, *run_, issued_);
                return;
            }
            held_->hold({mark,
                         [this, mark, run = run_, sequence = issued_]
                         {
                             put_behind(mark, *run, sequence);
                         },
                         {}});
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_WARN(K_SUBMISSION_LOG_CATEGORY,
                        "no host memory to put a queue behind a mark; the calling thread waits "
                        "instead");
            if (const Status waited = mark.wait(); waited != Status::Ok)
            {
                run_->fail(waited, issued_);
            }
        }
    }

    Status InOrderQueue::status() const noexcept
    {
        return run_->status();
    }

    Status InOrderQueue::settle() noexcept
    {
        // A cell that has failed changes no more, so its entry has nothing left to tell.
        std::erase_if(upstream_,
                      [this](const Upstream& upstream)
                      {
                          return take_over(upstream);
                      });
        return run_->status();
    }

    Status InOrderQueue::take_failure()
    {
        const Status failure = settle();
        if (failure != Status::Ok)
        {
            start_run(failure);
        }
        return failure;
    }

    Status InOrderQueue::wait_until_idle()
    {
        if (is_held())
        {
            std::vector<Mark> blockers;
            held_->list_blockers(nullptr, blockers);
            if (wait_for_this_thread(std::move(blockers)))
            {
                return Status::SelfWait;
            }
            held_->wait_until_released();
        }
        const Status ended = stream_->synchronise();
        if (ended != Status::Ok)
        {
            run_->fail(ended, 0);
        }
        // Whoever sees the commands as ended has to see their failure, which is why it goes first.
        marks_->progress().complete_up_to(issued_);
        return ended;
    }

    Status InOrderQueue::finish()
    {
        const Status ended = wait_until_idle();
        if (ended == Status::SelfWait)
        {
            return ended;
        }
        const Status first = settle();
        upstream_.clear();
        const Status failure = is_device_fatal(ended) ? ended : first;
        start_run(failure);
        return failure;
    }

    std::uint64_t InOrderQueue::issued() const noexcept
    {
        return issued_;
    }

    std::uint64_t InOrderQueue::completed() const noexcept
    {
        return marks_->progress().completed();
    }

    void InOrderQueue::record_held(StreamMarkRecord& record)
    {
        const Status recorded = record.record_in(*stream_);
        if (recorded == Status::Ok)
        {
            return;
        }
        SY_LOG_WARN(K_SUBMISSION_LOG_CATEGORY,
                    "a stream does not record a mark: {}; the thread that went on with the queue "
                    "waits for its commands instead",
                    status_name(recorded));
        if (const Status ended = stream_->synchronise(); ended != Status::Ok)
        {
            record.run->fail(ended, 0);
        }
        marks_->progress().complete_up_to(record.sequence);
    }

    void InOrderQueue::put_behind(const Mark& mark, FailureCell& run, std::uint64_t sequence)
    {
        const MarkRecord& point = mark.record();
        // Read before the status: a point the other queue has passed has its failure written.
        const bool is_passed = point.has_passed();
        if (const Status known = mark.status(); known != Status::Ok)
        {
            run.fail(known, sequence);
        }
        if (is_passed)
        {
            return;
        }
        if (const std::optional<Status> held = point.put_ahead_of(*stream_, marks_->backend()))
        {
            if (*held == Status::Ok)
            {
                return;
            }
            SY_LOG_WARN(
                K_SUBMISSION_LOG_CATEGORY,
                "a stream cannot be put behind a mark: {}; the calling thread waits instead",
                status_name(*held));
            if (is_device_fatal(*held))
            {
                run.fail(*held, sequence);
            }
        }
        if (const Status waited = mark.wait(); waited != Status::Ok)
        {
            run.fail(waited, sequence);
        }
    }

    void InOrderQueue::remember(const MarkRecord& point)
    {
        // A run that has ended fails no more, so its entry has nothing left to tell.
        std::erase_if(upstream_,
                      [this](const Upstream& upstream)
                      {
                          const bool has_ended = upstream.run->has_ended();
                          if (has_ended)
                          {
                              take_over(upstream);
                          }
                          return has_ended;
                      });
        const auto same = std::ranges::find(upstream_, point.run, &Upstream::run);
        if (same != upstream_.end())
        {
            same->sequence = std::max(same->sequence, point.sequence);
            return;
        }
        upstream_.push_back({point.run, point.sequence, issued_});
    }

    bool InOrderQueue::take_over(const Upstream& upstream) noexcept
    {
        const Status failure = upstream.run->status_up_to(upstream.sequence);
        if (failure != Status::Ok)
        {
            run_->fail(failure, upstream.wait);
        }
        return failure != Status::Ok;
    }

    void InOrderQueue::start_run(Status failure)
    {
        if (failure == Status::Ok && run_.use_count() == 1)
        {
            return;
        }
        try
        {
            auto next = std::make_shared<FailureCell>();
            if (is_device_fatal(failure))
            {
                next->fail(failure, 0);
            }
            run_->end();
            run_ = std::move(next);
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_ERROR(K_SUBMISSION_LOG_CATEGORY,
                         "no host memory for a new run of a queue; its status stays {}",
                         status_name(run_->status()));
        }
    }
} // namespace SushiSYCL::Runtime
