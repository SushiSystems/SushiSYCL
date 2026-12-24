/**************************************************************************/
/* queue_request.hpp                                                      */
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
 * @file queue_request.hpp
 * @brief Declares what a program asks of a new queue.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
    /// @brief Says what a new queue does with its commands.
    struct QueueRequest
    {
            bool is_in_order = false;  /**< Says whether they run one after the other. */
            bool is_timed = false;     /**< Says whether it notes when they ran. */
            bool only_records = false; /**< Says whether every command goes to a graph, so that it
                                          opens nothing on the device. */
    };
} // namespace SushiSYCL::Api
