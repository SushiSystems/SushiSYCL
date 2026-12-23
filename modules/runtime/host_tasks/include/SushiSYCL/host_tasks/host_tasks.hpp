/**************************************************************************/
/* host_tasks.hpp                                                         */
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
 * @file host_tasks.hpp
 * @brief Declares how work of the program runs between commands.
 * @author Mustafa Garip
 * @see modules/runtime/host_tasks/README.md
 */

#pragma once

#include <cstdint>
#include <functional>
#include <vector>

#include <SushiSYCL/host_tasks/host_threads.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Is work of the program; it throws nothing and returns its failure.
    using HostWork = std::move_only_function<Status()>;

    /// @brief Runs work on threads of the host once the commands before it have ended; any thread
    /// may call it.
    class HostTasks final
    {
        public:
            /// @brief Runs at most @p most_threads tasks at a time, at least 1.
            explicit HostTasks(std::uint32_t most_threads) noexcept;

            /**
             * @brief Runs @p work once every mark of @p behind is reached, and returns at once.
             *
             * Work behind a command that has failed is destroyed without running. The marks and the
             * queues put behind the result go on after the work has been destroyed.
             *
             * @return The mark of the end of the work, with its failure or that of a mark before it.
             */
            [[nodiscard]] Result<Mark> run(HostWork work, std::vector<Mark> behind);

        private:
            HostThreads threads_;
    };
} // namespace SushiSYCL::Runtime
