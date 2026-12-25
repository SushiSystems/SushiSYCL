/**************************************************************************/
/* processor_clock_linux.cpp                                              */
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
 * @file processor_clock_linux.cpp
 * @brief Implements the clock through the resource usage of the ended children.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "processor_clock.hpp"

#if !defined(_WIN32)

#include <sys/resource.h>

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Returns the seconds a `timeval` holds.
        std::chrono::duration<double> seconds_of(const timeval& value) noexcept
        {
            return std::chrono::seconds(value.tv_sec) + std::chrono::microseconds(value.tv_usec);
        }

        /// @brief Reads what the kernel adds up for the children this process has waited for.
        class ChildrenClock final : public ProcessorClock
        {
            public:
                std::chrono::duration<double> time() const override
                {
                    rusage usage{};
                    getrusage(RUSAGE_CHILDREN, &usage);
                    return seconds_of(usage.ru_utime) + seconds_of(usage.ru_stime);
                }
        };
    } // namespace

    OpenedClock open_processor_clock()
    {
        return {std::make_unique<ChildrenClock>(), ""};
    }
} // namespace CompileTimeBenchmark

#endif
