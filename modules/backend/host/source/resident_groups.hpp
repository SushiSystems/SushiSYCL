/**************************************************************************/
/* resident_groups.hpp                                                    */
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
 * @file resident_groups.hpp
 * @brief Declares the threads on which the work-groups of a launch run at once.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <mutex>

#include <SushiSYCL/status/status.hpp>

#include "host_workers.hpp"

namespace SushiSYCL::HostBackend
{
    struct GroupCommand;

    /**
     * @brief Runs every work-group of a launch on a thread of its own, one launch at a time.
     *
     * A group that waits for another one keeps its thread, so the threads that run the other
     * commands are not used. The system shares the processors among the groups.
     */
    class ResidentGroups final
    {
        public:
            /// @brief Plans @p count threads and starts none.
            explicit ResidentGroups(std::uint32_t count) noexcept;

            /// @brief Returns how many groups run at once.
            [[nodiscard]] std::uint32_t most_groups() const noexcept;

            /// @brief Starts the threads, unless they run; any thread may call it.
            /// @return `Status::BackendFailure` when the system starts no more threads.
            Status start();

            /// @brief Runs all groups of @p command and returns after the last; any thread that is
            /// not one of its own may call it.
            /// @pre `start` returned `Status::Ok`, and there are at most `most_groups()` groups.
            void run(const GroupCommand& command);

        private:
            std::uint32_t count_;
            std::mutex mutex_;
            std::unique_ptr<HostWorkers> workers_;
    };
} // namespace SushiSYCL::HostBackend
