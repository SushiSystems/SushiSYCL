/**************************************************************************/
/* failure_end.cpp                                                        */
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
 * @file failure_end.cpp
 * @brief Ends the program after failures no handler takes.
 * @author Mustafa Garip
 */

#include <exception>
#include <span>

#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/queues/queue_access.hpp>
#include <SushiSYCL/status/status_name.hpp>

#include "queues_log_category.hpp"

namespace SushiSYCL::Api
{
    void log_lost_exception(const char* text) noexcept
    {
        SY_LOG_ERROR(K_QUEUES_LOG_CATEGORY,
                     "a host task threw an exception that reached no async_handler: {}", text);
    }

    void end_after_failures(const Status* failures, std::size_t count) noexcept
    {
        for (const Status failure : std::span(failures, count))
        {
            SY_LOG_ERROR(K_QUEUES_LOG_CATEGORY, "a command failed: {}", status_name(failure));
        }
        // Only a FATAL record is certain to be written, with those before it, when the program ends.
        SY_LOG_FATAL(K_QUEUES_LOG_CATEGORY,
                     "neither the queue nor its context has an async_handler for the failures "
                     "above, so the program ends");
        std::terminate();
    }
} // namespace SushiSYCL::Api
