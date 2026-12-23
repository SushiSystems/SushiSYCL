/**************************************************************************/
/* retired_queues.cpp                                                     */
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
 * @file retired_queues.cpp
 * @brief Keeps queues nobody holds until their commands have ended.
 * @author Mustafa Garip
 */

#include <SushiSYCL/shared_queue/retired_queues.hpp>

#include <algorithm>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "shared_queue_log_category.hpp"

namespace SushiSYCL::Api
{
    void RetiredQueues::retire(std::unique_ptr<SharedQueue> queue) noexcept
    {
        collect();
        if (queue->has_drained())
        {
            return;
        }
        try
        {
            const std::scoped_lock lock(mutex_);
            queues_.push_back(std::move(queue));
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_WARN(K_SHARED_QUEUE_LOG_CATEGORY,
                        "no host memory to keep a queue nobody holds; the calling thread waits for "
                        "its commands");
        }
    }

    void RetiredQueues::collect() noexcept
    {
        std::unique_ptr<SharedQueue> ended;
        do
        {
            // The end of a queue runs code of the program, which may let go of another queue.
            ended.reset();
            const std::scoped_lock lock(mutex_);
            const auto found = std::ranges::find_if(queues_,
                                                    [](const std::unique_ptr<SharedQueue>& queue)
                                                    {
                                                        return queue->has_drained();
                                                    });
            if (found != queues_.end())
            {
                ended = std::move(*found);
                queues_.erase(found);
            }
        } while (ended != nullptr);
    }
} // namespace SushiSYCL::Api
