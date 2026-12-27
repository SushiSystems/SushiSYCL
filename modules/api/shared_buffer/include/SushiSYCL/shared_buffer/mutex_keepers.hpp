/**************************************************************************/
/* mutex_keepers.hpp                                                      */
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
 * @file mutex_keepers.hpp
 * @brief Declares how buffers with one mutex find one keeper.
 * @author Mustafa Garip
 * @see modules/api/shared_buffer/README.md
 */

#pragma once

#include <memory>
#include <mutex>
#include <unordered_map>

#include <SushiSYCL/buffer_requests/host_mutex_callbacks.hpp>

namespace SushiSYCL::Api
{
    class MutexKeeper;

    /// @brief Finds the keeper of a mutex; buffers with the same mutex share it, and any thread may
    /// ask.
    class MutexKeepers final
    {
        public:
            /// @brief Returns the keeper of @p mutex, which lives as long as somebody holds it, or
            /// null when @p mutex names none.
            [[nodiscard]] std::shared_ptr<MutexKeeper> keeper_of(const HostMutexCallbacks& mutex);

        private:
            std::mutex mutex_;
            std::unordered_map<const void*, std::weak_ptr<MutexKeeper>> keepers_;
    };
} // namespace SushiSYCL::Api
