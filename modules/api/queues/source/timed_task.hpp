/**************************************************************************/
/* timed_task.hpp                                                         */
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
 * @file timed_task.hpp
 * @brief Declares a host task that notes when it ran.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <chrono>
#include <utility>

#include <SushiSYCL/events/times_share.hpp>
#include <SushiSYCL/shared_queue/command_times.hpp>
#include <SushiSYCL/status/status.hpp>

#include "program_task.hpp"

namespace SushiSYCL::Api
{
    /// @brief Owns a task of the program and notes when it began and ended.
    class TimedTask final
    {
        public:
            /// @brief Takes @p task over and notes its times in @p times.
            TimedTask(ProgramTask task, TimesShare times) noexcept
                : task_(std::move(task)), times_(std::move(times))
            {
            }

            /// @brief Does the work.
            Status operator()() noexcept
            {
                const CommandTimes::Time start = std::chrono::steady_clock::now();
                const Status done = task_();
                times_.get()->note_host_work(start, std::chrono::steady_clock::now());
                return done;
            }

        private:
            ProgramTask task_;
            TimesShare times_;
    };
} // namespace SushiSYCL::Api
