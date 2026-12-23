/**************************************************************************/
/* stream_progress.hpp                                                    */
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
 * @file stream_progress.hpp
 * @brief Declares how far a stream has come and who waits for it.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <functional>
#include <mutex>
#include <vector>

namespace SushiSYCL::HostBackend
{
    /// @brief Counts the commands of a stream that have ended; any thread may call it.
    class StreamProgress final
    {
        public:
            /// @brief Returns whether the first @p count commands have ended.
            [[nodiscard]] bool has_reached(std::uint64_t count) const noexcept;

            /// @brief Blocks the calling thread until the first @p count commands have ended.
            void wait_until(std::uint64_t count);

            /**
             * @brief Keeps @p resume and calls it once the first @p count commands have ended.
             *
             * @return False, keeping nothing, when they already have.
             */
            [[nodiscard]] bool call_when_reached(std::uint64_t count, std::function<void()> resume);

            /// @brief Says that the first @p count commands have ended and wakes who waited.
            /// @pre @p count is not below the one of an earlier call.
            void reach(std::uint64_t count);

        private:
            /// @brief Holds one call that waits.
            struct Waiter
            {
                    std::uint64_t count;          /**< Is the count it waits for. */
                    std::function<void()> resume; /**< Is what it calls then. */
            };

            std::mutex mutex_;
            std::condition_variable moved_;
            std::atomic<std::uint64_t> reached_{0};
            std::vector<Waiter> waiters_;
    };
} // namespace SushiSYCL::HostBackend
