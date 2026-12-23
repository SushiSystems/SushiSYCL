/**************************************************************************/
/* profiling_queries.hpp                                                  */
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
 * @file profiling_queries.hpp
 * @brief Declares the questions about when a command ran.
 * @author Mustafa Garip
 * @see modules/api/events/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/event_tickets/command_period.hpp>

namespace SushiSYCL::Api
{
    /// @brief Marks a question about the times of a command: a type with `return_type` and
    /// `read(period)`.
    struct ProfilingQuestion
    {
    };
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace info::event_profiling
        {
            /// @brief Asks when the queue got the command, in nanoseconds.
            struct command_submit : SushiSYCL::Api::ProfilingQuestion
            {
                    using return_type = std::uint64_t;

                    /// @brief Returns the answer in @p period.
                    static constexpr return_type
                    read(const SushiSYCL::Api::CommandPeriod& period) noexcept
                    {
                        return period.submitted;
                    }
            };

            /// @brief Asks when the command began, in nanoseconds of the same clock.
            struct command_start : SushiSYCL::Api::ProfilingQuestion
            {
                    using return_type = std::uint64_t;

                    /// @brief Returns the answer in @p period.
                    static constexpr return_type
                    read(const SushiSYCL::Api::CommandPeriod& period) noexcept
                    {
                        return period.started;
                    }
            };

            /// @brief Asks when the command had ended, in nanoseconds of the same clock.
            struct command_end : SushiSYCL::Api::ProfilingQuestion
            {
                    using return_type = std::uint64_t;

                    /// @brief Returns the answer in @p period.
                    static constexpr return_type
                    read(const SushiSYCL::Api::CommandPeriod& period) noexcept
                    {
                        return period.ended;
                    }
            };
        } // namespace info::event_profiling
    } // namespace sushisycl_v0
} // namespace sycl
