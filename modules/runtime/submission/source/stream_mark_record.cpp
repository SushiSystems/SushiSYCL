/**************************************************************************/
/* stream_mark_record.cpp                                                 */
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
 * @file stream_mark_record.cpp
 * @brief Implements the point that a marker of a stream marks.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "stream_mark_record.hpp"

#include <utility>

#include <SushiSYCL/submission/held_commands.hpp>

#include "mark_pool.hpp"

namespace SushiSYCL::Runtime
{
    StreamMarkRecord::StreamMarkRecord(std::unique_ptr<Marker> marker) noexcept
        : marker_(std::move(marker))
    {
    }

    Status StreamMarkRecord::wait()
    {
        if (!has_passed())
        {
            const Status waited = marker_->wait();
            if (waited != Status::Ok)
            {
                run->fail(waited, 0);
                return waited;
            }
            pool->progress().complete_up_to(sequence);
        }
        return run->status_up_to(sequence);
    }

    Result<bool> StreamMarkRecord::is_reached()
    {
        if (has_passed())
        {
            return true;
        }
        const Result<bool> reached = marker_->is_reached();
        if (!reached)
        {
            run->fail(reached.status(), 0);
        }
        else if (reached.value())
        {
            pool->progress().complete_up_to(sequence);
        }
        return reached;
    }

    const Marker* StreamMarkRecord::marker() const noexcept
    {
        return marker_.get();
    }

    std::optional<Status> StreamMarkRecord::put_ahead_of(Stream& stream,
                                                         std::uint32_t backend) const
    {
        if (pool->backend() != backend)
        {
            return std::nullopt;
        }
        return stream.wait_for(*marker_);
    }

    bool StreamMarkRecord::has_passed() const noexcept
    {
        return gate.is_open() && pool->progress().completed() >= sequence;
    }

    bool StreamMarkRecord::belongs_to(const MarkPool& other) const noexcept
    {
        return pool.get() == &other;
    }

    void StreamMarkRecord::list_blockers(std::vector<Mark>& blockers) const
    {
        if (holder != nullptr)
        {
            holder->list_blockers(this, blockers);
        }
    }

    void StreamMarkRecord::retire() noexcept
    {
        run.reset();
        holder.reset();
        // The pool may end with this share, after it has the record back.
        const std::shared_ptr<MarkPool> last_share = std::move(pool);
        last_share->give_back(*this);
    }

    Status StreamMarkRecord::record_in(Stream& stream)
    {
        return stream.record(*marker_);
    }
} // namespace SushiSYCL::Runtime
