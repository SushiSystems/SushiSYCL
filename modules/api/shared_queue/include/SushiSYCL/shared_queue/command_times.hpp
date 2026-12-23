/**************************************************************************/
/* command_times.hpp                                                      */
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
 * @file command_times.hpp
 * @brief Declares where a timed queue notes when a command ran.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#pragma once

#include <atomic>
#include <chrono>
#include <cstdint>
#include <variant>

#include <SushiSYCL/event_tickets/command_period.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/submission/mark.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Keeps when one command was given, began and ended, for as long as somebody has a share.
     *
     * The one who creates it holds the first share. The times are noted once, before anybody reads
     * them.
     */
    class CommandTimes final
    {
        public:
            /// @brief Is a point of the host's clock.
            using Time = std::chrono::steady_clock::time_point;

            /// @brief Notes that the command is given now.
            CommandTimes() noexcept;

            CommandTimes(const CommandTimes&) = delete;
            CommandTimes& operator=(const CommandTimes&) = delete;
            CommandTimes(CommandTimes&&) = delete;
            CommandTimes& operator=(CommandTimes&&) = delete;

            /// @brief Takes a share.
            void retain() noexcept;

            /// @brief Gives a share back; the last one destroys the object.
            void release() noexcept;

            /// @brief Notes the marks around the command, or the failure to make one.
            void note_marks(Result<Runtime::Mark> start, Result<Runtime::Mark> end) noexcept;

            /// @brief Notes that the host did the work from @p start to @p end.
            void note_host_work(Time start, Time end) noexcept;

            /**
             * @brief Returns the times and blocks the calling thread until a marked command has ended.
             *
             * @pre Work of the host has ended or will never run.
             * @return `Status::Unsupported` for a command that never ran.
             */
            [[nodiscard]] Result<CommandPeriod> read() const;

        private:
            ~CommandTimes() = default;

            /// @brief Holds the marks around a command of a device.
            struct MarkPair
            {
                    Runtime::Mark start; /**< Is behind the commands before. */
                    Runtime::Mark end;   /**< Is behind the command. */
            };

            /// @brief Holds the times of a host task.
            struct HostPeriod
            {
                    Time start; /**< Is when it began. */
                    Time end;   /**< Is when it returned. */
            };

            /// @brief Returns the period from @p start to @p end.
            [[nodiscard]] CommandPeriod period_of(Time start, Time end) const noexcept;

            /// @brief Returns the times the marks of @p pair kept, once the second is reached.
            [[nodiscard]] Result<CommandPeriod> read_marks(const MarkPair& pair) const;

            Time submitted_;
            std::atomic<std::uint32_t> shares_{1};
            std::variant<Status, MarkPair, HostPeriod> source_{Status::Unsupported};
    };
} // namespace SushiSYCL::Api
