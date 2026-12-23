/**************************************************************************/
/* queue_scratch.hpp                                                      */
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
 * @file queue_scratch.hpp
 * @brief Declares the memory the kernels of one queue use one after the other.
 * @author Mustafa Garip
 * @see modules/runtime/usm/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::Runtime
{
    class InOrderQueue;
    class UsmHeap;

    /// @brief Points to the two parts of a queue's scratch memory.
    struct ScratchBlock
    {
            std::uint32_t* counters = nullptr; /**< Points to the counters. */
            void* bytes = nullptr;             /**< Points to the bytes, aligned to 64. */
    };

    /**
     * @brief Keeps device memory for the kernels of one queue and lets it grow.
     *
     * A counter is 0 when a kernel begins, and each kernel leaves it so. Whoever may call the queue
     * may call this.
     */
    class QueueScratch final
    {
        public:
            /// @brief Holds nothing yet; @p heap and @p queue outlive the object.
            QueueScratch(UsmHeap& heap, InOrderQueue& queue) noexcept;

            QueueScratch(const QueueScratch&) = delete;
            QueueScratch& operator=(const QueueScratch&) = delete;
            QueueScratch(QueueScratch&& other) noexcept;
            QueueScratch& operator=(QueueScratch&&) = delete;

            /// @brief Frees the memory behind the commands of the queue.
            ~QueueScratch();

            /**
             * @brief Returns memory for the next kernel of the queue.
             *
             * Memory that has to grow is allocated and freed as commands of the queue.
             * @return The failure of the queue or of the allocation.
             */
            [[nodiscard]] Result<ScratchBlock> reserve(std::uint64_t counters, std::uint64_t bytes);

        private:
            /// @brief Replaces the memory by a larger one, with every counter at 0.
            Status grow(std::uint64_t counters, std::uint64_t bytes);

            UsmHeap& heap_;
            InOrderQueue& queue_;
            void* memory_ = nullptr;
            std::uint64_t counters_ = 0;
            std::uint64_t bytes_ = 0;
    };
} // namespace SushiSYCL::Runtime
