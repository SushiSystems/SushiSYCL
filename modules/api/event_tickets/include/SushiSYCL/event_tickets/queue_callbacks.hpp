/**************************************************************************/
/* queue_callbacks.hpp                                                    */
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
 * @file queue_callbacks.hpp
 * @brief Declares what a program hangs on a queue of the library.
 * @author Mustafa Garip
 * @see modules/api/event_tickets/README.md
 */

#pragma once

#include <cstddef>
#include <exception>

#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds an object of the program for as long as the queue lives; the library reads
    /// nothing in it.
    struct QueueCallbacks
    {
            void* data = nullptr;                  /**< Points to the object. */
            void (*destroy)(void* data) = nullptr; /**< Destroys the object, throwing nothing. */
            void (*report)(void* data, const Status* failures, std::size_t count) =
                nullptr; /**< Hands failures, also none, and what was kept to the program's handler;
                              only the program calls it. */
            void (*keep)(void* data, const std::exception_ptr& exception) =
                nullptr; /**< Keeps what a host task threw for `report`; it throws nothing itself. */
    };
} // namespace SushiSYCL::Api
