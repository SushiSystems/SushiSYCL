/**************************************************************************/
/* mark_pool.cpp                                                          */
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
 * @file mark_pool.cpp
 * @brief Keeps the records of a queue's marks.
 * @author Mustafa Garip
 * @see modules/runtime/submission/README.md
 */

#include "mark_pool.hpp"

#include <new>
#include <utility>

namespace SushiSYCL::Runtime
{
    MarkPool::MarkPool(Context& context, std::uint32_t backend, MarkerTiming timing) noexcept
        : context_(context), backend_(backend), timing_(timing)
    {
    }

    Result<MarkRecord*> MarkPool::take()
    {
        const MarkRecord* const oldest = oldest_free();
        if (oldest == nullptr)
        {
            return create();
        }
        if (oldest->sequence > progress_.completed())
        {
            const Result<bool> reached = oldest->marker->is_reached();
            if (!reached)
            {
                return reached.status();
            }
            if (!reached.value())
            {
                return create();
            }
        }
        return pop_free();
    }

    void MarkPool::give_back(MarkRecord& record) noexcept
    {
        const std::scoped_lock lock(free_mutex_);
        record.next = nullptr;
        if (last_free_ == nullptr)
        {
            first_free_ = &record;
        }
        else
        {
            last_free_->next = &record;
        }
        last_free_ = &record;
    }

    std::uint32_t MarkPool::backend() const noexcept
    {
        return backend_;
    }

    QueueProgress& MarkPool::progress() noexcept
    {
        return progress_;
    }

    MarkRecord* MarkPool::oldest_free() const noexcept
    {
        const std::scoped_lock lock(free_mutex_);
        return first_free_;
    }

    MarkRecord* MarkPool::pop_free() noexcept
    {
        const std::scoped_lock lock(free_mutex_);
        MarkRecord* const record = first_free_;
        first_free_ = record->next;
        if (first_free_ == nullptr)
        {
            last_free_ = nullptr;
        }
        return record;
    }

    Result<MarkRecord*> MarkPool::create()
    {
        Result<std::unique_ptr<Marker>> marker = context_.create_marker(timing_);
        if (!marker)
        {
            return marker.status();
        }
        try
        {
            auto record = std::make_unique<MarkRecord>();
            record->marker = std::move(marker).value();
            records_.push_back(std::move(record));
            return records_.back().get();
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }
} // namespace SushiSYCL::Runtime
