/**************************************************************************/
/* completion_tickets.cpp                                                 */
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
 * @file completion_tickets.cpp
 * @brief Keeps the words tickets are written to, and compares them.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "completion_tickets.hpp"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <new>
#include <utility>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "hip_log_category.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Counts the words of a block, which fill one page.
        constexpr std::size_t K_BLOCK_WORDS = 1024;

        /// @brief Returns whether the GPU has written the ticket of @p slot.
        bool has_ticket(const TicketSlot& slot) noexcept
        {
            const std::atomic_ref<std::uint32_t> word(*slot.word);
            return word.load(std::memory_order_acquire) == slot.ticket;
        }
    } // namespace

    CompletionTickets::CompletionTickets(std::shared_ptr<const HipDevice> device) noexcept
        : device_(std::move(device)), memory_(device_)
    {
    }

    CompletionTickets::~CompletionTickets()
    {
        for (void* const block : blocks_)
        {
            static_cast<void>(memory_.release(Runtime::MemoryKind::Host, block));
        }
    }

    Result<TicketSlot*> CompletionTickets::take()
    {
        const std::lock_guard lock(mutex_);
        const auto holds_ticket = [](const TicketSlot* slot)
        {
            return has_ticket(*slot);
        };
        // The slot given back last comes first.
        auto found = std::find_if(idle_.rbegin(), idle_.rend(), holds_ticket);
        if (found == idle_.rend())
        {
            if (const Status added = add_block(); added != Status::Ok)
            {
                return added;
            }
            found = idle_.rbegin();
        }
        TicketSlot* const slot = std::exchange(*found, idle_.back());
        idle_.pop_back();
        return slot;
    }

    void CompletionTickets::give_back(TicketSlot* slot) noexcept
    {
        const std::lock_guard lock(mutex_);
        // The list has room for every slot since add_block(), so this does not throw.
        idle_.push_back(slot);
    }

    Status CompletionTickets::write(GpuBackend::StreamHandle stream, TicketSlot& slot)
    {
        const std::uint32_t next = slot.ticket + 1;
        const Status written = device_->call(device_->api().stream_write_value_32,
                                             GpuBackend::object_of<void*>(stream), slot.word, next,
                                             K_WRITE_VALUE_DEFAULT);
        if (written == Status::Ok)
        {
            slot.ticket = next;
        }
        return written;
    }

    Status CompletionTickets::check(const TicketSlot& slot) const
    {
        if (has_ticket(slot))
        {
            return Status::Ok;
        }
        SY_LOG_ERROR(K_HIP_LOG_CATEGORY,
                     "a wait for the GPU returned but the ticket behind its commands is missing: the "
                     "commands did not run to their end, as after a reset of the driver (TdrDelay on "
                     "Windows); the device is lost to this process");
        return Status::DeviceLost;
    }

    Status CompletionTickets::add_block()
    {
        const Result<void*> block =
            memory_.allocate(Runtime::MemoryKind::Host, K_BLOCK_WORDS * sizeof(std::uint32_t));
        if (!block)
        {
            return block.status();
        }
        auto* const words = static_cast<std::uint32_t*>(block.value());
        std::fill_n(words, K_BLOCK_WORDS, 0U);
        const std::size_t before = slots_.size();
        try
        {
            idle_.reserve(before + K_BLOCK_WORDS);
            blocks_.reserve(blocks_.size() + 1);
            slots_.resize(before + K_BLOCK_WORDS);
        }
        catch (const std::bad_alloc&)
        {
            static_cast<void>(memory_.release(Runtime::MemoryKind::Host, block.value()));
            return Status::OutOfHostMemory;
        }
        blocks_.push_back(block.value());
        for (std::size_t index = 0; index < K_BLOCK_WORDS; ++index)
        {
            TicketSlot& slot = slots_[before + index];
            slot.word = words + index;
            idle_.push_back(&slot);
        }
        return Status::Ok;
    }
} // namespace SushiSYCL::HipBackend
