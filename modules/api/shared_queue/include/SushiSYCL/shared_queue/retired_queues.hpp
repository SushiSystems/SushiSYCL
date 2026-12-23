/**************************************************************************/
/* retired_queues.hpp                                                     */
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
 * @file retired_queues.hpp
 * @brief Declares the place where queues nobody holds finish their commands.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <memory>
#include <mutex>
#include <vector>

#include <SushiSYCL/shared_queue/shared_queue.hpp>

namespace SushiSYCL::Api
{
    /// @brief Destroys a queue once its commands have ended, so that letting go of a queue blocks
    /// nobody; any thread may call it.
    class RetiredQueues final
    {
        public:
            RetiredQueues() = default;
            RetiredQueues(const RetiredQueues&) = delete;
            RetiredQueues& operator=(const RetiredQueues&) = delete;
            RetiredQueues(RetiredQueues&&) = delete;
            RetiredQueues& operator=(RetiredQueues&&) = delete;

            /// @brief Waits for the queues that are left.
            ~RetiredQueues() = default;

            /// @brief Takes @p queue, and destroys it at once when its commands have ended.
            void retire(std::unique_ptr<SharedQueue> queue) noexcept;

            /// @brief Destroys the queues whose commands have ended since.
            void collect() noexcept;

        private:
            std::mutex mutex_;
            std::vector<std::unique_ptr<SharedQueue>> queues_;
    };
} // namespace SushiSYCL::Api
