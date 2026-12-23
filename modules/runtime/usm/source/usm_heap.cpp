/**************************************************************************/
/* usm_heap.cpp                                                           */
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
 * @file usm_heap.cpp
 * @brief Allocates unified shared memory and frees it once no command uses it.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#include <SushiSYCL/usm/usm_heap.hpp>

#include <algorithm>
#include <iterator>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "memory_commands.hpp"
#include "usm_log_category.hpp"

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Returns whether freeing memory may let an allocation that failed so succeed.
        bool is_out_of_memory(Status status) noexcept
        {
            return status == Status::OutOfDeviceMemory || status == Status::OutOfHostMemory;
        }
    } // namespace

    UsmHeap::UsmHeap(Context& context) noexcept
        : context_(context), ordered_(context.capability<OrderedMemoryCapability>())
    {
    }

    UsmHeap::~UsmHeap()
    {
        collect_all();
    }

    Result<void*> UsmHeap::allocate(MemoryKind kind, std::size_t size, std::size_t alignment)
    {
        collect();
        Result<void*> allocated = context_.memory().allocate(kind, size, alignment);
        if (is_out_of_memory(allocated.status()) && collect_all())
        {
            allocated = context_.memory().allocate(kind, size, alignment);
        }
        return allocated;
    }

    Status UsmHeap::release(void* pointer)
    {
        return pointer == nullptr ? Status::Ok : context_.memory().release(pointer);
    }

    Result<void*> UsmHeap::allocate_on(InOrderQueue& queue, MemoryKind kind, std::size_t size,
                                       std::size_t alignment)
    {
        void* pointer = nullptr;
        const Status given =
            ordered_ != nullptr && kind == MemoryKind::Device
                ? queue.issue_now(OrderedAllocation{*ordered_, size, alignment, pointer})
                : queue.issue_now(ImmediateAllocation{*this, kind, size, alignment, pointer});
        if (given != Status::Ok)
        {
            return given;
        }
        return pointer;
    }

    Status UsmHeap::release_on(InOrderQueue& queue, MemoryKind kind, void* pointer)
    {
        if (pointer == nullptr)
        {
            return Status::Ok;
        }
        if (ordered_ != nullptr && kind == MemoryKind::Device)
        {
            return queue.issue(OrderedRelease{*ordered_, pointer});
        }
        if (defer(queue, pointer))
        {
            return Status::Ok;
        }
        SY_LOG_WARN(
            K_USM_LOG_CATEGORY,
            "a free cannot be put behind its queue; the calling thread waits for the queue");
        const Status ended = queue.wait_until_idle();
        if (ended == Status::SelfWait)
        {
            return ended;
        }
        const Status freed = context_.memory().release(pointer);
        return ended != Status::Ok ? ended : freed;
    }

    std::optional<PointerInfo> UsmHeap::describe(const void* pointer) const
    {
        return context_.memory().describe(pointer);
    }

    void UsmHeap::collect() noexcept
    {
        std::vector<DeferredFree> reached;
        {
            const std::scoped_lock lock(deferred_mutex_);
            try
            {
                reached.reserve(deferred_.size());
            }
            catch (const std::bad_alloc&)
            {
                return;
            }
            // From the newest on: a reached mark answers for the earlier marks of its queue.
            for (std::size_t index = deferred_.size(); index-- > 0;)
            {
                const Result<bool> is_reached = deferred_[index].mark.is_reached();
                if (!is_reached || is_reached.value())
                {
                    reached.push_back(std::move(deferred_[index]));
                    deferred_[index] = std::move(deferred_.back());
                    deferred_.pop_back();
                }
            }
        }
        for (const DeferredFree& entry : reached)
        {
            static_cast<void>(context_.memory().release(entry.pointer));
        }
    }

    bool UsmHeap::defer(InOrderQueue& queue, void* pointer)
    {
        Result<Mark> mark = queue.mark();
        if (!mark)
        {
            return false;
        }
        const std::scoped_lock lock(deferred_mutex_);
        try
        {
            deferred_.push_back({pointer, std::move(mark).value()});
            return true;
        }
        catch (const std::bad_alloc&)
        {
            return false;
        }
    }

    bool UsmHeap::collect_all() noexcept
    {
        std::vector<DeferredFree> entries;
        {
            const std::scoped_lock lock(deferred_mutex_);
            // A mark that is not issued may wait for the very thread that needs the memory.
            const auto held = std::ranges::stable_partition(deferred_,
                                                            [](const DeferredFree& entry)
                                                            {
                                                                return !entry.mark.is_issued();
                                                            });
            entries.assign(std::make_move_iterator(held.begin()),
                           std::make_move_iterator(held.end()));
            deferred_.erase(held.begin(), held.end());
        }
        for (const DeferredFree& entry : entries)
        {
            // A failure before the mark is the queue's own to report; the memory is unused by now.
            static_cast<void>(entry.mark.wait());
            static_cast<void>(context_.memory().release(entry.pointer));
        }
        return !entries.empty();
    }
} // namespace SushiSYCL::Runtime
