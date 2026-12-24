/**************************************************************************/
/* recorded_shared_queue.hpp                                              */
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
 * @file recorded_shared_queue.hpp
 * @brief Declares a shared queue over a context that records, and what a program hangs on it.
 * @author Mustafa Garip
 * @see tests/api/shared_queue/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

/// @brief Is a copy of 4 bytes between places nobody reads.
inline constexpr SushiSYCL::Runtime::CopyCommand K_SHARED_COPY{nullptr, nullptr, 4};

/// @brief Owns a queue with its context, and counts how often the queue's end reaches the program.
class RecordedSharedQueue final
{
    public:
        /// @brief Holds an empty queue that runs its commands in @p order.
        explicit RecordedSharedQueue(SushiSYCL::Api::QueueOrder order)
            : RecordedSharedQueue(SushiSYCL::Api::QueueSettings{order})
        {
        }

        /// @brief Holds an empty queue that treats its commands as @p settings say.
        explicit RecordedSharedQueue(SushiSYCL::Api::QueueSettings settings)
            : queue_(SushiSYCL::Api::SharedQueue::create(
                         {&context_, &heap_, 1, 0, {}, {}}, settings,
                         {&ends_, &RecordedSharedQueue::count_end, nullptr}, retired_)
                         .value())
        {
        }

        RecordedSharedQueue(const RecordedSharedQueue&) = delete;
        RecordedSharedQueue& operator=(const RecordedSharedQueue&) = delete;
        RecordedSharedQueue(RecordedSharedQueue&&) = delete;
        RecordedSharedQueue& operator=(RecordedSharedQueue&&) = delete;

        ~RecordedSharedQueue()
        {
            let_go();
        }

        /// @brief Returns the queue.
        SushiSYCL::Api::SharedQueue& operator*() const noexcept
        {
            return *queue_;
        }

        /// @brief Returns the queue.
        SushiSYCL::Api::SharedQueue* operator->() const noexcept
        {
            return queue_;
        }

        /// @brief Returns the context of the queue.
        SushiSYCL::RecordingBackend::RecordingContext& context() noexcept
        {
            return context_;
        }

        /// @brief Returns the answers and the calls of the context.
        SushiSYCL::RecordingBackend::Recording& recording() noexcept
        {
            return context_.recording();
        }

        /// @brief Returns where the queue goes when nobody holds it.
        SushiSYCL::Api::RetiredObjects& retired() noexcept
        {
            return retired_;
        }

        /// @brief Returns how often the queue has ended.
        int ends() const noexcept
        {
            return ends_;
        }

        /// @brief Gives the share of this object back, once.
        void let_go() noexcept
        {
            if (queue_ != nullptr)
            {
                queue_->release();
                queue_ = nullptr;
            }
        }

        /// @brief Issues a copy behind @p earlier and returns its name.
        template <typename... Tickets>
        SushiSYCL::Api::EventTicket copy_behind(const Tickets&... earlier)
        {
            const SushiSYCL::Api::EventReference events[] = {{nullptr, {}}, {queue_, earlier}...};
            SushiSYCL::Api::EventTicket ticket;
            static_cast<void>(
                queue_->issue(K_SHARED_COPY, {events, sizeof...(Tickets) + 1}, ticket));
            return ticket;
        }

    private:
        /// @brief Adds one to the number @p data points to.
        static void count_end(void* data)
        {
            ++*static_cast<int*>(data);
        }

        SushiSYCL::RecordingBackend::RecordingContext context_;
        SushiSYCL::Runtime::UsmHeap heap_{context_};
        int ends_ = 0;
        SushiSYCL::Api::RetiredObjects retired_;
        SushiSYCL::Api::SharedQueue* queue_;
};
