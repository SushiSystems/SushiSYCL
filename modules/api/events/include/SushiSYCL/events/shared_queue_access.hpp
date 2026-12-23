/**************************************************************************/
/* shared_queue_access.hpp                                                */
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
 * @file shared_queue_access.hpp
 * @brief Declares the library functions that share a queue and wait for its commands.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Takes a share of @p queue, which lives as long as somebody has one.
    SUSHISYCL_API void retain_queue(SharedQueue& queue) noexcept;

    /// @brief Gives a share of @p queue back.
    SUSHISYCL_API void release_queue(SharedQueue& queue) noexcept;

    /// @brief Returns the number of the backend behind @p queue.
    [[nodiscard]] SUSHISYCL_API std::uint32_t backend_of_queue(const SharedQueue& queue) noexcept;

    /// @brief Returns what the program hung on @p queue.
    [[nodiscard]] SUSHISYCL_API QueueCallbacks
    callbacks_of_queue(const SharedQueue& queue) noexcept;

    /// @brief Blocks the calling thread until the command @p ticket names has ended.
    /// @return `Status::SelfWait` at once in a host task the command is behind.
    [[nodiscard]] SUSHISYCL_API Status wait_for_event(SharedQueue& queue,
                                                      const EventTicket& ticket) noexcept;

    /// @brief Says whether the command @p ticket names has ended.
    [[nodiscard]] SUSHISYCL_API Status has_event_ended(SharedQueue& queue,
                                                       const EventTicket& ticket,
                                                       bool& has_ended) noexcept;

    /// @brief Blocks the calling thread until every command of @p queue has ended.
    /// @return `Status::SelfWait` at once in a host task one of them is, or is behind.
    [[nodiscard]] SUSHISYCL_API Status wait_for_queue(SharedQueue& queue) noexcept;

    /// @brief Moves up to @p capacity failures of @p queue known by now to @p failures.
    /// @param count Gets how many there were room for.
    [[nodiscard]] SUSHISYCL_API Status take_failures(SharedQueue& queue, Status* failures,
                                                     std::size_t capacity,
                                                     std::size_t& count) noexcept;
} // namespace SushiSYCL::Api
