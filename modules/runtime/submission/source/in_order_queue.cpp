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
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "mark_pool.hpp"
#include "mark_record.hpp"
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
          run_(std::make_shared<FailureCell>())
    {
    }

    InOrderQueue::~InOrderQueue()
    {
        static_cast<void>(wait_until_idle());
        run_->end();
    }

    Result<Mark> InOrderQueue::mark()
    {
        const Result<MarkRecord*> taken = marks_->take();
        if (!taken)
        {
            return taken.status();
        }
        MarkRecord& record = *taken.value();
        const Status recorded = stream_->record(*record.marker);
        if (recorded != Status::Ok)
        {
            marks_->give_back(record);
            return recorded;
        }
        record.sequence = issued_;
        record.run = run_;
        record.pool = marks_;
        return Mark(record);
    }

    void InOrderQueue::after(const Mark& mark)
    {
        const MarkRecord& point = mark.record();
        if (point.pool == marks_)
        {
            return;
        }
        ++issued_;
        // Read before the status: a point the other queue has passed has its failure written.
        const bool is_passed = point.pool->progress().completed() >= point.sequence;
        if (const Status known = mark.status(); known != Status::Ok)
        {
            run_->fail(known, issued_);
        }
        if (is_passed)
        {
            return;
        }
        if (point.pool->backend() == marks_->backend())
        {
            const Status held = stream_->wait_for(*point.marker);
            if (held == Status::Ok && remember(point))
            {
                return;
            }
            SY_LOG_WARN(
                K_SUBMISSION_LOG_CATEGORY,
                "a stream cannot be put behind a mark: {}; the calling thread waits instead",
                status_name(held == Status::Ok ? Status::OutOfHostMemory : held));
            if (is_device_fatal(held))
            {
                run_->fail(held, issued_);
            }
        }
        if (const Status waited = mark.wait(); waited != Status::Ok)
        {
            run_->fail(waited, issued_);
        }
    }

    Status InOrderQueue::status() const noexcept
    {
        return run_->status();
    }

    Status InOrderQueue::settle() noexcept
    {
        for (const Upstream& upstream : upstream_)
        {
            take_failure(upstream);
        }
        return run_->status();
    }

    Status InOrderQueue::wait_until_idle()
    {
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

    bool InOrderQueue::remember(const MarkRecord& point)
    {
        // A run that has ended fails no more, so its entry has nothing left to tell.
        std::erase_if(upstream_,
                      [this](const Upstream& upstream)
                      {
                          const bool has_ended = upstream.run->has_ended();
                          if (has_ended)
                          {
                              take_failure(upstream);
                          }
                          return has_ended;
                      });
        const auto same = std::ranges::find(upstream_, point.run, &Upstream::run);
        if (same != upstream_.end())
        {
            same->sequence = std::max(same->sequence, point.sequence);
            return true;
        }
        try
        {
            upstream_.push_back({point.run, point.sequence, issued_});
            return true;
        }
        catch (const std::bad_alloc&)
        {
            return false;
        }
    }

    void InOrderQueue::take_failure(const Upstream& upstream) noexcept
    {
        const Status failure = upstream.run->status_up_to(upstream.sequence);
        if (failure != Status::Ok)
        {
            run_->fail(failure, upstream.wait);
        }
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
