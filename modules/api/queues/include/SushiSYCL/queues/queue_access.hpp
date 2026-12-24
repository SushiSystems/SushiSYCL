/**************************************************************************/
/* queue_access.hpp                                                       */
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
 * @file queue_access.hpp
 * @brief Declares the library functions that make a queue and give it commands.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/events/command_times_access.hpp>
#include <SushiSYCL/queues/byte_rows.hpp>
#include <SushiSYCL/queues/host_task_request.hpp>
#include <SushiSYCL/queues/queue_request.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Makes a queue of @p device and gives the caller its first share.
     *
     * @param callbacks Belong to the queue when the call succeeds, and to the caller otherwise.
     */
    [[nodiscard]] SUSHISYCL_API Status create_queue(DeviceHandle device,
                                                    const QueueRequest& request,
                                                    const QueueCallbacks& callbacks,
                                                    SharedQueue*& queue) noexcept;

    /// @brief Returns how the device of @p queue wants a range to be cut into groups.
    [[nodiscard]] SUSHISYCL_API RangeDivision range_division_of(const SharedQueue& queue) noexcept;

    /**
     * @brief Launches a kernel behind @p dependencies; the kernel object is copied.
     *
     * @param times Gets the first share of the command's times, or null when the queue is not timed
     *        or fails; the other commands do the same.
     * @return `Status::Unsupported` for a kernel that was not compiled for the device.
     */
    [[nodiscard]] SUSHISYCL_API Status issue_launch(SharedQueue& queue,
                                                    const LaunchRequest& request,
                                                    const Dependencies& dependencies,
                                                    EventTicket& ticket,
                                                    CommandTimes*& times) noexcept;

    /// @brief Copies @p size bytes, at least one, between two places that do not overlap.
    [[nodiscard]] SUSHISYCL_API Status issue_copy(SharedQueue& queue, void* destination,
                                                  const void* source, std::size_t size,
                                                  const Dependencies& dependencies,
                                                  EventTicket& ticket,
                                                  CommandTimes*& times) noexcept;

    /// @brief Copies the bytes of @p source_rows, at least one, in their order to those of
    /// @p destination_rows, which have at least as many; the two do not overlap.
    [[nodiscard]] SUSHISYCL_API Status issue_row_copy(
        SharedQueue& queue, void* destination, const ByteRows& destination_rows, const void* source,
        const ByteRows& source_rows, const Dependencies& dependencies, EventTicket& ticket,
        CommandTimes*& times) noexcept;

    /// @brief Writes @p element @p count times, at least once.
    /// @pre @p destination is aligned to the size of the element.
    [[nodiscard]] SUSHISYCL_API Status issue_set(SharedQueue& queue, void* destination,
                                                 SetElement element, std::size_t count,
                                                 const Dependencies& dependencies,
                                                 EventTicket& ticket,
                                                 CommandTimes*& times) noexcept;

    /// @brief Gives a command that does nothing, whose event ends after @p dependencies.
    [[nodiscard]] SUSHISYCL_API Status issue_nothing(SharedQueue& queue,
                                                     const Dependencies& dependencies,
                                                     EventTicket& ticket,
                                                     CommandTimes*& times) noexcept;

    /// @brief Says which commands of its queue a barrier waits for.
    enum class BarrierKind : std::uint32_t
    {
        BehindDependencies, /**< Those it names. */
        BehindEverything,   /**< All before it. */
    };

    /// @brief Gives a command that does nothing, whose event ends after @p dependencies and what
    /// @p kind says, and which every later command of the queue waits for.
    [[nodiscard]] SUSHISYCL_API Status issue_barrier(SharedQueue& queue, BarrierKind kind,
                                                     const Dependencies& dependencies,
                                                     EventTicket& ticket,
                                                     CommandTimes*& times) noexcept;

    /// @brief Says what a command does with a semaphore of another interface of the GPU.
    enum class SemaphoreAction : std::uint32_t
    {
        Wait,   /**< It holds the commands that follow. */
        Signal, /**< It tells that those before have ended. */
    };

    /// @brief Holds the use of an imported semaphore.
    struct SemaphoreUse
    {
            SemaphoreAction action = SemaphoreAction::Wait; /**< Says what is done with it. */
            std::uintptr_t semaphore = 0;                   /**< Names it for the device. */
            std::uint64_t value = 0; /**< Is waited for or set, if the semaphore counts. */
    };

    /// @brief Returns whether the commands of @p queue run one after the other.
    [[nodiscard]] SUSHISYCL_API bool runs_in_order(const SharedQueue& queue) noexcept;

    /// @brief Gives the command @p use describes, behind @p dependencies; it is given after a
    /// failure of the queue too.
    /// @pre The queue runs its commands in order, and the semaphore was imported for its device.
    [[nodiscard]] SUSHISYCL_API Status issue_semaphore(SharedQueue& queue, const SemaphoreUse& use,
                                                       const Dependencies& dependencies,
                                                       EventTicket& ticket,
                                                       CommandTimes*& times) noexcept;

    /// @brief Runs the work of @p request on a thread of the host, behind @p dependencies.
    /// @param request Belongs to the library from the call on, whatever it returns.
    [[nodiscard]] SUSHISYCL_API Status issue_host_task(SharedQueue& queue,
                                                       const HostTaskRequest& request,
                                                       const Dependencies& dependencies,
                                                       EventTicket& ticket,
                                                       CommandTimes*& times) noexcept;

    class SharedExecutable;

    /// @brief Launches @p graph as one command, behind @p dependencies and its launch before.
    /// @return `Status::GraphMisuse` for a queue of another device and for one that records.
    [[nodiscard]] SUSHISYCL_API Status issue_graph(SharedQueue& queue, SharedExecutable& graph,
                                                   const Dependencies& dependencies,
                                                   EventTicket& ticket,
                                                   CommandTimes*& times) noexcept;

    /// @brief Logs that a host task threw an exception with @p text nobody asked for.
    SUSHISYCL_API void log_lost_exception(const char* text) noexcept;

    /// @brief Logs @p count failures, also none, that nobody handles, and ends the program.
    [[noreturn]] SUSHISYCL_API void end_after_failures(const Status* failures,
                                                       std::size_t count) noexcept;
} // namespace SushiSYCL::Api
