/**************************************************************************/
/* host_mutex.hpp                                                         */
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
 * @file host_mutex.hpp
 * @brief Makes the callbacks for a mutex that guards the data of a buffer.
 * @author Mustafa Garip
 * @see modules/api/buffers/README.md
 */

#pragma once

#include <mutex>

#include <SushiSYCL/buffer_requests/host_mutex_callbacks.hpp>

namespace SushiSYCL::Api
{
    /// @brief Returns the callbacks for @p mutex, which stays the program's.
    [[nodiscard]] inline HostMutexCallbacks host_mutex_callbacks(std::mutex& mutex) noexcept
    {
        return {&mutex,
                [](void* held) noexcept
                {
                    static_cast<std::mutex*>(held)->lock();
                },
                [](void* held) noexcept
                {
                    static_cast<std::mutex*>(held)->unlock();
                }};
    }
} // namespace SushiSYCL::Api
