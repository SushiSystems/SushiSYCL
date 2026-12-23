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

#include "mark_pool.hpp"
#include "mark_record.hpp"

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

    Status Mark::wait() const
    {
        if (record_->pool->progress().completed() < record_->sequence)
        {
            const Status waited = record_->marker->wait();
            if (waited != Status::Ok)
            {
                record_->run->fail(waited, 0);
                return waited;
            }
            record_->pool->progress().complete_up_to(record_->sequence);
        }
        return status();
    }

    Result<bool> Mark::is_reached() const
    {
        if (record_->pool->progress().completed() >= record_->sequence)
        {
            return true;
        }
        const Result<bool> reached = record_->marker->is_reached();
        if (!reached)
        {
            record_->run->fail(reached.status(), 0);
        }
        else if (reached.value())
        {
            record_->pool->progress().complete_up_to(record_->sequence);
        }
        return reached;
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
        return record_->marker->elapsed_since(*earlier.record_->marker);
    }

    const MarkRecord& Mark::record() const noexcept
    {
        return *record_;
    }

    void Mark::release() noexcept
    {
        if (record_ != nullptr && record_->holders.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            // The pool may end with this share, after it has the record back.
            const std::shared_ptr<MarkPool> pool = std::move(record_->pool);
            record_->run.reset();
            pool->give_back(*record_);
        }
    }
} // namespace SushiSYCL::Runtime
