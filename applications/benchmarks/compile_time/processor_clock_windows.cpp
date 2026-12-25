/**************************************************************************/
/* processor_clock_windows.cpp                                            */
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
 * @file processor_clock_windows.cpp
 * @brief Implements the clock through a job object that holds this process and its children.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "processor_clock.hpp"

#if defined(_WIN32)

#include <cstdint>
#include <ratio>
#include <system_error>
#include <utility>

#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Is the unit in which Windows counts processor time.
        using Ticks = std::chrono::duration<std::int64_t, std::ratio<1, 10'000'000>>;

        /// @brief Returns the ticks a `FILETIME` holds.
        Ticks ticks_of(const FILETIME& time) noexcept
        {
            ULARGE_INTEGER value{};
            value.LowPart = time.dwLowDateTime;
            value.HighPart = time.dwHighDateTime;
            return Ticks(static_cast<std::int64_t>(value.QuadPart));
        }

        /// @brief Returns the processor time of this process.
        Ticks own_time() noexcept
        {
            FILETIME created{};
            FILETIME ended{};
            FILETIME system{};
            FILETIME user{};
            GetProcessTimes(GetCurrentProcess(), &created, &ended, &system, &user);
            return ticks_of(system) + ticks_of(user);
        }

        /// @brief Reads the job that this process and all it starts are in.
        class JobClock final : public ProcessorClock
        {
            public:
                /// @brief Takes over @p job, which holds this process.
                explicit JobClock(HANDLE job) noexcept : job_(job)
                {

                }

                JobClock(const JobClock&) = delete;
                JobClock& operator=(const JobClock&) = delete;
                JobClock(JobClock&&) = delete;
                JobClock& operator=(JobClock&&) = delete;

                ~JobClock() override
                {
                    CloseHandle(job_);
                }

                std::chrono::duration<double> time() const override
                {
                    JOBOBJECT_BASIC_ACCOUNTING_INFORMATION totals{};
                    QueryInformationJobObject(job_, JobObjectBasicAccountingInformation, &totals,
                                              sizeof(totals), nullptr);
                    return Ticks(totals.TotalUserTime.QuadPart + totals.TotalKernelTime.QuadPart) -
                           own_time();
                }

            private:
                HANDLE job_; /**< Is closed at the end. */
        };

        /// @brief Returns no clock and what the last failed call of this thread reports.
        OpenedClock refused(const char* call)
        {
            const std::string reason =
                std::system_category().message(static_cast<int>(GetLastError()));
            return {nullptr, std::string(call) + ": " + reason};
        }
    } // namespace

    OpenedClock open_processor_clock()
    {
        const HANDLE job = CreateJobObjectW(nullptr, nullptr);
        if (job == nullptr)
        {
            return refused("CreateJobObjectW");
        }
        auto clock = std::make_unique<JobClock>(job);
        if (AssignProcessToJobObject(job, GetCurrentProcess()) == 0)
        {
            return refused("AssignProcessToJobObject");
        }
        return {std::move(clock), ""};
    }
} // namespace CompileTimeBenchmark

#endif
