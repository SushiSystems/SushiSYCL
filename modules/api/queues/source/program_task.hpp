/**************************************************************************/
/* program_task.hpp                                                       */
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
 * @file program_task.hpp
 * @brief Declares the owner of a host task the program handed over.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <utility>

#include <SushiSYCL/queues/host_task_request.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::Api
{
    /// @brief Owns the object of a request and does its work when called.
    class ProgramTask final
    {
        public:
            /// @brief Takes the object of @p request over.
            explicit ProgramTask(const HostTaskRequest& request) noexcept : request_(request)
            {
            }

            ProgramTask(const ProgramTask&) = delete;
            ProgramTask& operator=(const ProgramTask&) = delete;
            ProgramTask& operator=(ProgramTask&&) = delete;

            ProgramTask(ProgramTask&& other) noexcept : request_(std::exchange(other.request_, {}))
            {
            }

            ~ProgramTask()
            {
                if (request_.data != nullptr)
                {
                    request_.destroy(request_.data);
                }
            }

            /// @brief Does the work, which is a success for the queue also when it throws.
            Status operator()() noexcept
            {
                request_.run(request_.data);
                return Status::Ok;
            }

        private:
            HostTaskRequest request_;
    };
} // namespace SushiSYCL::Api
