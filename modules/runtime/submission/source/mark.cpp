/**************************************************************************/
/* mark.cpp                                                               */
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
 * @file mark.cpp
 * @brief Shares a record between the copies of a mark.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include <SushiSYCL/submission/mark.hpp>

#include <atomic>
#include <memory>
#include <utility>

#include "mark_record.hpp"
#include "self_wait.hpp"

namespace SushiSYCL::Runtime
{
    Mark::Mark(MarkRecord& record) noexcept : record_(&record)
    {
        record_->holders.fetch_add(1, std::memory_order_relaxed);
    }

    Mark::Mark(const Mark& other) noexcept : Mark(*other.record_)
    {
    }

    Mark::Mark(Mark&& other) noexcept : record_(std::exchange(other.record_, nullptr))
    {
    }

    Mark& Mark::operator=(const Mark& other) noexcept
    {
        return *this = Mark(other);
    }

    Mark& Mark::operator=(Mark&& other) noexcept
    {
        if (this != &other)
        {
            release();
            record_ = std::exchange(other.record_, nullptr);
        }
        return *this;
    }

    Mark::~Mark()
    {
        release();
    }

    bool Mark::is_issued() const noexcept
    {
        return record_->gate.is_open();
    }

    bool Mark::wake_when_issued(std::shared_ptr<IssueWaiter> waiter) const noexcept
    {
        return record_->gate.wake_when_open(std::move(waiter));
    }

    Status Mark::wait() const
    {
        if (!is_issued())
        {
            if (wait_for_this_thread({*this}))
            {
                return Status::SelfWait;
            }
            record_->gate.wait();
        }
        return record_->wait();
    }

    Result<bool> Mark::is_reached() const
    {
        return is_issued() ? record_->is_reached() : false;
    }

    Status Mark::status() const noexcept
    {
        return record_->run->status_up_to(record_->sequence);
    }

    std::uint64_t Mark::sequence() const noexcept
    {
        return record_->sequence;
    }

    Result<std::chrono::nanoseconds> Mark::elapsed_since(const Mark& earlier) const
    {
        const Marker* const end = record_->marker();
        const Marker* const start = earlier.record_->marker();
        if (end == nullptr || start == nullptr)
        {
            return Status::Unsupported;
        }
        return end->elapsed_since(*start);
    }

    Result<std::chrono::steady_clock::time_point> Mark::reached_at() const
    {
        const Marker* const marker = record_->marker();
        if (marker == nullptr)
        {
            return Status::Unsupported;
        }
        return marker->reached_at();
    }

    MarkRecord& Mark::record() const noexcept
    {
        return *record_;
    }

    void Mark::release() noexcept
    {
        if (record_ != nullptr && record_->holders.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            record_->retire();
        }
    }
} // namespace SushiSYCL::Runtime
