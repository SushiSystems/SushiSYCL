/**************************************************************************/
/* barrier_functions.hpp                                                  */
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
 * @file barrier_functions.hpp
 * @brief Declares the barriers of a queue as functions that return no event.
 * @author Mustafa Garip
 * @see modules/extension/enqueue_functions/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/events/event.hpp>
#include <SushiSYCL/queues/handler.hpp>
#include <SushiSYCL/queues/queue.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Holds the later commands of @p target until those before have ended.
            inline void barrier(queue target)
            {
                target.ext_oneapi_submit_barrier();
            }

            /// @brief Holds the later commands of the queue until those before, and those the group
            /// depends on, have ended.
            inline void barrier(handler& group)
            {
                group.ext_oneapi_barrier();
            }

            /// @brief Holds the later commands of @p target until those @p earlier names have ended.
            inline void partial_barrier(queue target, const std::vector<event>& earlier)
            {
                target.ext_oneapi_submit_barrier(earlier);
            }

            /// @brief Holds the later commands of the queue until those @p earlier names, and those
            /// the group depends on, have ended.
            inline void partial_barrier(handler& group, const std::vector<event>& earlier)
            {
                group.ext_oneapi_barrier(earlier);
            }
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
