/**************************************************************************/
/* retired_objects.cpp                                                    */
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
 * @file retired_objects.cpp
 * @brief Keeps objects nobody holds until the device has done with them.
 * @author Mustafa Garip
 */

#include <SushiSYCL/shared_queue/retired_objects.hpp>

#include <algorithm>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "shared_queue_log_category.hpp"

namespace SushiSYCL::Api
{
    void RetiredObjects::retire(std::unique_ptr<Drainable> object) noexcept
    {
        collect();
        if (object->has_drained())
        {
            return;
        }
        try
        {
            const std::scoped_lock lock(mutex_);
            objects_.push_back(std::move(object));
        }
        catch (const std::bad_alloc&)
        {
            SY_LOG_WARN(K_SHARED_QUEUE_LOG_CATEGORY,
                        "no host memory to keep an object nobody holds; the calling thread waits "
                        "until the device has done with it");
        }
    }

    void RetiredObjects::collect() noexcept
    {
        std::unique_ptr<Drainable> ended;
        do
        {
            // The end of an object may run code of the program, which may let go of another one.
            ended.reset();
            const std::scoped_lock lock(mutex_);
            const auto found = std::ranges::find_if(objects_,
                                                    [](const std::unique_ptr<Drainable>& object)
                                                    {
                                                        return object->has_drained();
                                                    });
            if (found != objects_.end())
            {
                ended = std::move(*found);
                objects_.erase(found);
            }
        } while (ended != nullptr);
    }
} // namespace SushiSYCL::Api
