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

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/commands/range_division.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Makes a queue of @p device and gives the caller its first share.
     *
     * @param callbacks Belong to the queue when the call succeeds, and to the caller otherwise.
     */
    [[nodiscard]] SUSHISYCL_API Status create_queue(DeviceHandle device, bool is_in_order,
                                                    const QueueCallbacks& callbacks,
                                                    SharedQueue*& queue) noexcept;

    /// @brief Returns how the device of @p queue wants a range to be cut into groups.
    [[nodiscard]] SUSHISYCL_API RangeDivision range_division_of(const SharedQueue& queue) noexcept;

    /// @brief Launches a kernel behind @p dependencies; the kernel object is copied.
    /// @return `Status::Unsupported` for a kernel that was not compiled for the device.
    [[nodiscard]] SUSHISYCL_API Status issue_launch(SharedQueue& queue,
                                                    const LaunchRequest& request,
                                                    const Dependencies& dependencies,
                                                    EventTicket& ticket) noexcept;

    /// @brief Copies @p size bytes, at least one, between two places that do not overlap.
    [[nodiscard]] SUSHISYCL_API Status issue_copy(SharedQueue& queue, void* destination,
                                                  const void* source, std::size_t size,
                                                  const Dependencies& dependencies,
                                                  EventTicket& ticket) noexcept;

    /// @brief Writes @p element @p count times, at least once.
    /// @pre @p destination is aligned to the size of the element.
    [[nodiscard]] SUSHISYCL_API Status issue_set(SharedQueue& queue, void* destination,
                                                 SetElement element, std::size_t count,
                                                 const Dependencies& dependencies,
                                                 EventTicket& ticket) noexcept;

    /// @brief Gives a command that does nothing, whose event ends after @p dependencies.
    [[nodiscard]] SUSHISYCL_API Status issue_nothing(SharedQueue& queue,
                                                     const Dependencies& dependencies,
                                                     EventTicket& ticket) noexcept;

    /// @brief Logs @p count failures nobody handles and ends the program.
    [[noreturn]] SUSHISYCL_API void end_after_failures(const Status* failures,
                                                       std::size_t count) noexcept;
} // namespace SushiSYCL::Api
