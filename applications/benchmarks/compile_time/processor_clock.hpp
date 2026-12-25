/**************************************************************************/
/* processor_clock.hpp                                                    */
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
 * @file processor_clock.hpp
 * @brief Declares the clock that counts the processor time of the programs a process starts.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#pragma once

#include <chrono>
#include <memory>
#include <string>

namespace CompileTimeBenchmark
{
    /// @brief Counts the processor time of the started programs and of everything they start.
    class ProcessorClock
    {
        public:
            virtual ~ProcessorClock() = default;

            /// @brief Returns the time all ended programs have taken, in user and in system code.
            [[nodiscard]] virtual std::chrono::duration<double> time() const = 0;
    };

    /// @brief Holds an open clock, or why the system gave none.
    struct OpenedClock
    {
            std::unique_ptr<ProcessorClock> clock; /**< Is null when there is a problem. */
            std::string problem;                   /**< Is empty when the clock runs. */
    };

    /// @brief Opens the clock of the system for the programs started from here on.
    [[nodiscard]] OpenedClock open_processor_clock();
} // namespace CompileTimeBenchmark
