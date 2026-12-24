/**************************************************************************/
/* kept_queue.hpp                                                         */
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
 * @file kept_queue.hpp
 * @brief Keeps a queue alive from inside the library.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <SushiSYCL/event_tickets/share.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>

namespace SushiSYCL::Api
{
    /// @brief Counts the shares of a queue without passing the boundary of the library.
    struct KeptQueueSharing
    {
            /// @brief Takes a share of @p queue.
            static void retain(SharedQueue& queue) noexcept
            {
                queue.retain();
            }

            /// @brief Gives a share of @p queue back.
            static void release(SharedQueue& queue) noexcept
            {
                queue.release();
            }
    };

    /// @brief Keeps a queue alive, or holds none.
    using KeptQueue = Share<SharedQueue, KeptQueueSharing>;

    /// @brief Returns a new share of @p queue.
    [[nodiscard]] inline KeptQueue keep(SharedQueue& queue) noexcept
    {
        queue.retain();
        return KeptQueue(&queue);
    }
} // namespace SushiSYCL::Api
