/**************************************************************************/
/* host_task.hpp                                                          */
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
 * @file host_task.hpp
 * @brief Declares one host task on its way to a thread.
 * @author Mustafa Garip
 * @see modules/runtime/host_tasks/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <vector>

#include <SushiSYCL/host_tasks/host_tasks.hpp>
#include <SushiSYCL/host_tasks/host_threads.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/issue_waiter.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Takes a thread only once its marks are issued, so that no thread waits for the host.
    class HostTask final : public IssueWaiter,
                           public HostThreadTask,
                           public std::enable_shared_from_this<HostTask>
    {
        public:
            /// @brief Runs @p work on @p threads behind the marks of @p behind and then reaches
            /// @p end.
            HostTask(HostThreads& threads, HostWork work, std::vector<Mark> behind,
                     HostPoint end) noexcept;

            /// @brief Goes on to the next mark that is not issued, or to a thread.
            void resume() noexcept override;

            /// @brief Waits for the device, runs the work and reaches the end.
            void run() noexcept override;

        private:
            /// @brief Waits for the marks and returns the first failure before one of them.
            Status wait_for_marks() const noexcept;

            HostThreads& threads_;
            HostWork work_;
            std::vector<Mark> behind_;
            std::size_t issued_ = 0;
            HostPoint end_;
    };
} // namespace SushiSYCL::Runtime
