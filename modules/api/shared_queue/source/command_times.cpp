/**************************************************************************/
/* command_times.cpp                                                      */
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
 * @file command_times.cpp
 * @brief Implements the notes of when a command ran.
 * @author Mustafa Garip
 * @see modules/api/shared_queue/README.md
 */

#include <SushiSYCL/shared_queue/command_times.hpp>

#include <utility>

namespace SushiSYCL::Api
{
    namespace
    {
        /// @brief Returns @p time in nanoseconds since the clock began.
        std::uint64_t nanoseconds_of(CommandTimes::Time time) noexcept
        {
            return static_cast<std::uint64_t>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(time.time_since_epoch())
                    .count());
        }
    } // namespace

    CommandTimes::CommandTimes() noexcept : submitted_(std::chrono::steady_clock::now())
    {
    }

    void CommandTimes::retain() noexcept
    {
        shares_.fetch_add(1, std::memory_order_relaxed);
    }

    void CommandTimes::release() noexcept
    {
        if (shares_.fetch_sub(1, std::memory_order_acq_rel) == 1)
        {
            delete this;
        }
    }

    void CommandTimes::note_marks(Result<Runtime::Mark> start, Result<Runtime::Mark> end) noexcept
    {
        if (start && end)
        {
            source_ = MarkPair{std::move(start).value(), std::move(end).value()};
            return;
        }
        source_ = start ? end.status() : start.status();
    }

    void CommandTimes::note_host_work(Time start, Time end) noexcept
    {
        source_ = HostPeriod{start, end};
    }

    Result<CommandPeriod> CommandTimes::read() const
    {
        if (const auto* const pair = std::get_if<MarkPair>(&source_))
        {
            return read_marks(*pair);
        }
        if (const auto* const period = std::get_if<HostPeriod>(&source_))
        {
            return period_of(period->start, period->end);
        }
        return std::get<Status>(source_);
    }

    CommandPeriod CommandTimes::period_of(Time start, Time end) const noexcept
    {
        return {nanoseconds_of(submitted_), nanoseconds_of(start), nanoseconds_of(end)};
    }

    Result<CommandPeriod> CommandTimes::read_marks(const MarkPair& pair) const
    {
        // A failed command has an end all the same; only a point this thread owes has none.
        if (pair.end.wait() == Status::SelfWait)
        {
            return Status::SelfWait;
        }
        const Result<Time> start = pair.start.reached_at();
        const Result<std::chrono::nanoseconds> length = pair.end.elapsed_since(pair.start);
        if (!start || !length)
        {
            return start ? length.status() : start.status();
        }
        return period_of(start.value(), start.value() + length.value());
    }
} // namespace SushiSYCL::Api
