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

#include <iterator>
#include <new>
#include <utility>

#include <SushiSYCL/logging/log.hpp>

#include "shared_queue_log_category.hpp"

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns the state of @p object; without host memory to look it counts as held.
        DrainState state_of(Drainable& object) noexcept
        {
            try
            {
                return object.drain_state();
            }
            catch (const std::bad_alloc&)
            {
                return DrainState::Held;
            }
        }
    } // namespace

    RetiredObjects::~RetiredObjects()
    {
        bool has_ended_one = true;
        while (has_ended_one)
        {
            // The objects end here, outside the list, because an end may retire another object.
            has_ended_one = !take(DrainState::Held).empty();
        }
    }

    void RetiredObjects::retire(std::unique_ptr<Drainable> object) noexcept
    {
        collect();
        if (state_of(*object) == DrainState::Drained)
        {
            return;
        }
        try
        {
            Objects one;
            one.push_back(std::move(object));
            const std::scoped_lock lock(mutex_);
            objects_.splice(objects_.end(), one);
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
        // The end of an object may run code of the program, so it comes without the lock.
        static_cast<void>(take(DrainState::Drained));
    }

    bool RetiredObjects::collect_all() noexcept
    {
        return !take(DrainState::Running).empty();
    }

    RetiredObjects::Objects RetiredObjects::take(DrainState latest) noexcept
    {
        Objects taken;
        const std::scoped_lock lock(mutex_);
        for (auto object = objects_.begin(); object != objects_.end();)
        {
            const auto next = std::next(object);
            if (state_of(**object) <= latest)
            {
                taken.splice(taken.end(), objects_, object);
            }
            object = next;
        }
        return taken;
    }
} // namespace SushiSYCL::Api
