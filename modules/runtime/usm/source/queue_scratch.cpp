/**************************************************************************/
/* queue_scratch.cpp                                                      */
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
 * @file queue_scratch.cpp
 * @brief Implements the memory the kernels of one queue use one after the other.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#include <SushiSYCL/usm/queue_scratch.hpp>

#include <algorithm>
#include <cstddef>
#include <utility>

#include <SushiSYCL/backend_interface/memory.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

namespace SushiSYCL::Runtime
{
    namespace
    {
        /// @brief Aligns the bytes behind the counters.
        constexpr std::uint64_t K_ALIGNMENT = 64;

        /// @brief Returns how many bytes @p counters take, up to where the other bytes begin.
        constexpr std::uint64_t counter_bytes(std::uint64_t counters) noexcept
        {
            const std::uint64_t size = counters * sizeof(std::uint32_t);
            return (size + K_ALIGNMENT - 1) / K_ALIGNMENT * K_ALIGNMENT;
        }

        /// @brief Returns a size that holds @p needed and saves the next few allocations.
        constexpr std::uint64_t grown(std::uint64_t held, std::uint64_t needed) noexcept
        {
            return needed <= held ? held : std::max(needed, 2 * held);
        }
    } // namespace

    QueueScratch::QueueScratch(UsmHeap& heap, InOrderQueue& queue) noexcept
        : heap_(heap), queue_(queue)
    {
    }

    QueueScratch::QueueScratch(QueueScratch&& other) noexcept
        : heap_(other.heap_),
          queue_(other.queue_),
          memory_(std::exchange(other.memory_, nullptr)),
          counters_(std::exchange(other.counters_, 0)),
          bytes_(std::exchange(other.bytes_, 0))
    {
    }

    QueueScratch::~QueueScratch()
    {
        static_cast<void>(heap_.release_on(queue_, MemoryKind::Device, memory_));
    }

    Result<ScratchBlock> QueueScratch::reserve(std::uint64_t counters, std::uint64_t bytes)
    {
        if (counters > counters_ || bytes > bytes_)
        {
            const Status status = grow(grown(counters_, counters), grown(bytes_, bytes));
            if (status != Status::Ok)
            {
                return status;
            }
        }
        if (memory_ == nullptr)
        {
            return ScratchBlock{};
        }
        return ScratchBlock{static_cast<std::uint32_t*>(memory_),
                            static_cast<std::byte*>(memory_) + counter_bytes(counters_)};
    }

    Status QueueScratch::grow(std::uint64_t counters, std::uint64_t bytes)
    {
        const Result<void*> allocated = heap_.allocate_on(
            queue_, MemoryKind::Device, counter_bytes(counters) + bytes, K_ALIGNMENT);
        if (!allocated)
        {
            return allocated.status();
        }
        const Status cleared =
            counters == 0
                ? Status::Ok
                : queue_.issue(SetCommand{allocated.value(), {0, sizeof(std::uint32_t)}, counters});
        if (cleared != Status::Ok)
        {
            static_cast<void>(heap_.release_on(queue_, MemoryKind::Device, allocated.value()));
            return cleared;
        }
        static_cast<void>(heap_.release_on(queue_, MemoryKind::Device, memory_));
        memory_ = allocated.value();
        counters_ = counters;
        bytes_ = bytes;
        return Status::Ok;
    }
} // namespace SushiSYCL::Runtime
