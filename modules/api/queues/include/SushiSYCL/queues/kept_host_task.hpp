/**************************************************************************/
/* kept_host_task.hpp                                                     */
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
 * @file kept_host_task.hpp
 * @brief Keeps the callable of a host task on the program's side.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <exception>
#include <utility>

#include <SushiSYCL/event_tickets/queue_callbacks.hpp>
#include <SushiSYCL/queues/host_task_request.hpp>

namespace SushiSYCL::Api
{
    /// @brief Holds a callable the library runs once, and keeps what it throws in the program.
    /// @tparam Task Is called without arguments.
    template <typename Task>
    class KeptHostTask final
    {
        public:
            /// @brief Returns the request for @p task.
            /// @param callbacks Take what it throws; they outlive the task.
            [[nodiscard]] static HostTaskRequest request_of(Task task,
                                                            const QueueCallbacks& callbacks)
            {
                return {new KeptHostTask(std::move(task), callbacks), &KeptHostTask::run,
                        &KeptHostTask::destroy};
            }

        private:
            KeptHostTask(Task task, const QueueCallbacks& callbacks)
                : task_(std::move(task)), callbacks_(callbacks)
            {
            }

            /// @brief Calls the task @p data points to.
            static void run(void* data) noexcept
            {
                KeptHostTask& self = *static_cast<KeptHostTask*>(data);
                try
                {
                    self.task_();
                }
                catch (...)
                {
                    self.callbacks_.keep(self.callbacks_.data, std::current_exception());
                }
            }

            /// @brief Destroys the task @p data points to.
            static void destroy(void* data) noexcept
            {
                delete static_cast<KeptHostTask*>(data);
            }

            Task task_;
            QueueCallbacks callbacks_;
    };
} // namespace SushiSYCL::Api
