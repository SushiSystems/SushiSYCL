/**************************************************************************/
/* event_pool.cpp                                                         */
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
 * @file event_pool.cpp
 * @brief Creates events in blocks and uses each again once it is over.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "event_pool.hpp"

#include <algorithm>
#include <new>
#include <utility>

#include "level_zero_errors.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    EventPool::EventPool(const LevelZeroApi& api, void* context) noexcept
        : api_(api), context_(context)
    {
    }

    EventPool::~EventPool()
    {
        // Nobody is left to return a failure to, and each is logged.
        for (Block& block : blocks_)
        {
            for (const std::unique_ptr<EventUse>& use : block.uses)
            {
                static_cast<void>(checked("zeEventDestroy", api_.event_destroy(use->event)));
            }
            static_cast<void>(checked("zeEventPoolDestroy", api_.event_pool_destroy(block.pool)));
            static_cast<void>(checked("zeMemFree", api_.mem_free(context_, block.ticks)));
        }
    }

    Result<std::shared_ptr<EventUse>> EventPool::take()
    {
        try
        {
            EventUse* use = nullptr;
            {
                const std::lock_guard lock(mutex_);
                Result<EventUse*> found = take_old();
                if (found && found.value() == nullptr)
                {
                    found = take_new();
                }
                if (!found)
                {
                    return found.status();
                }
                use = found.value();
            }
            return std::shared_ptr<EventUse>(use,
                                             [this](EventUse* over)
                                             {
                                                 give_back(over);
                                             });
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
    }

    Status EventPool::end_waits(std::vector<std::shared_ptr<EventUse>>& waits,
                                const EventUse& later)
    {
        try
        {
            const std::lock_guard lock(mutex_);
            for (const std::shared_ptr<EventUse>& use : waits)
            {
                use->waits_end.push_back({&later, later.turn});
            }
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        // Each is given back here, which takes the lock again.
        waits.clear();
        return Status::Ok;
    }

    Result<EventUse*> EventPool::take_old()
    {
        // A slow stream's event may stand first, so a few behind it are asked too.
        constexpr int K_TRIES = 4;
        for (int attempt = 0; attempt < K_TRIES && first_ != nullptr; ++attempt)
        {
            EventUse* const use = first_;
            first_ = use->next;
            last_ = first_ == nullptr ? nullptr : last_;
            use->next = nullptr;
            const bool is_ready = is_over(*use);
            const Status status = is_ready && use->is_given
                                      ? checked("zeEventHostReset", api_.event_reset(use->event))
                                      : Status::Ok;
            if (is_ready && status == Status::Ok)
            {
                use->is_given = false;
                use->waits_end.clear();
                ++use->turn;
                return use;
            }
            (last_ == nullptr ? first_ : last_->next) = use;
            last_ = use;
            if (status != Status::Ok)
            {
                return status;
            }
        }
        return static_cast<EventUse*>(nullptr);
    }

    bool EventPool::is_over(const EventUse& use) const
    {
        const auto is_past = [this](const EventTurn& later)
        {
            // An event that is in a later use was signalled in this one.
            return later.use->turn != later.turn || api_.event_query(later.use->event) == 0;
        };
        return !use.is_given ||
               (api_.event_query(use.event) == 0 && std::ranges::all_of(use.waits_end, is_past));
    }

    Result<EventUse*> EventPool::take_new()
    {
        if (blocks_.empty() || blocks_.back().uses.size() == K_BLOCK_EVENTS)
        {
            const Status status = add_block();
            if (status != Status::Ok)
            {
                return status;
            }
        }
        Block& block = blocks_.back();
        auto use = std::make_unique<EventUse>();
        EventDescription description;
        description.index = static_cast<std::uint32_t>(block.uses.size());
        // The host reads what the work before the event wrote, without another command.
        description.signal_scope = K_SCOPE_HOST;
        const Status status =
            checked("zeEventCreate", api_.event_create(block.pool, &description, &use->event));
        if (status != Status::Ok)
        {
            return status;
        }
        use->ticks = block.ticks + description.index;
        block.uses.push_back(std::move(use));
        return block.uses.back().get();
    }

    Status EventPool::add_block()
    {
        Block block;
        block.uses.reserve(K_BLOCK_EVENTS);
        blocks_.reserve(blocks_.size() + 1);
        EventPoolDescription events;
        events.flags = K_EVENT_HOST_VISIBLE;
        events.count = K_BLOCK_EVENTS;
        // No list of devices means every device of the context.
        const Status status =
            checked("zeEventPoolCreate",
                    api_.event_pool_create(context_, &events, 0, nullptr, &block.pool));
        if (status != Status::Ok)
        {
            return status;
        }
        const HostMemoryDescription memory;
        void* ticks = nullptr;
        const Status allocated =
            checked("zeMemAllocHost",
                    api_.mem_alloc_host(context_, &memory, K_BLOCK_EVENTS * sizeof(std::uint64_t),
                                        alignof(std::uint64_t), &ticks));
        if (allocated != Status::Ok)
        {
            static_cast<void>(checked("zeEventPoolDestroy", api_.event_pool_destroy(block.pool)));
            return allocated;
        }
        block.ticks = static_cast<std::uint64_t*>(ticks);
        blocks_.push_back(std::move(block));
        return Status::Ok;
    }

    void EventPool::give_back(EventUse* use) noexcept
    {
        const std::lock_guard lock(mutex_);
        use->next = nullptr;
        (last_ == nullptr ? first_ : last_->next) = use;
        last_ = use;
    }
} // namespace SushiSYCL::LevelZeroBackend
