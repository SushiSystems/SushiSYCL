/**************************************************************************/
/* host_mutex_callbacks.hpp                                               */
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
 * @file host_mutex_callbacks.hpp
 * @brief Declares the callbacks for a mutex of the program that guards the data of a buffer.
 * @author Mustafa Garip
 * @see modules/api/buffer_requests/README.md
 */

#pragma once

namespace SushiSYCL::Api
{
    /// @brief Names a mutex of the program that guards the data of a buffer; the library reads
    /// nothing in it.
    struct HostMutexCallbacks
    {
            void* mutex = nullptr; /**< Points to the mutex, which outlives the buffer, or is null. */
            void (*lock)(void* mutex) noexcept = nullptr; /**< Locks it, and may block for long. */
            void (*unlock)(void* mutex) noexcept =
                nullptr; /**< Unlocks it on the thread that locked it. */
    };
} // namespace SushiSYCL::Api
