/**************************************************************************/
/* queue_share.hpp                                                        */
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
 * @file queue_share.hpp
 * @brief Declares the share an event or a queue of SYCL has in a queue of the library.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <cstddef>
#include <SushiSYCL/event_tickets/event_reference.hpp>
#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/event_tickets/share.hpp>
#include <SushiSYCL/events/shared_queue_access.hpp>
#include <SushiSYCL/exceptions/failure.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the shares of a queue.
    struct QueueSharing
    {
            /// @brief Takes a share of @p queue.
            static void retain(SharedQueue& queue) noexcept
            {
                retain_queue(queue);
            }

            /// @brief Gives a share of @p queue back.
            static void release(SharedQueue& queue) noexcept
            {
                release_queue(queue);
            }
    };

    /// @brief Keeps a queue of the library alive, or holds none.
    using QueueShare = Share<SharedQueue, QueueSharing>;

    /// @brief Hands the failures of @p queue known by now, and what its host tasks threw, to the
    /// handler of the program.
    inline void report_failures(SharedQueue& queue)
    {
        constexpr std::size_t K_ROOM = 8;
        Status failures[K_ROOM];
        std::size_t count = 0;
        do
        {
            require(take_failures(queue, failures, K_ROOM, count), "the search for failures");
            const QueueCallbacks callbacks = callbacks_of_queue(queue);
            callbacks.report(callbacks.data, failures, count);
        } while (count == K_ROOM);
    }
} // namespace SushiSYCL::Api
