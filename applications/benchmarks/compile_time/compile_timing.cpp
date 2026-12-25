/**************************************************************************/
/* compile_timing.cpp                                                     */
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
 * @file compile_timing.cpp
 * @brief Implements the timing of compiles that take turns.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#include "compile_timing.hpp"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <iomanip>
#include <ostream>
#include <system_error>

namespace CompileTimeBenchmark
{
    namespace
    {
        /// @brief Compiles @p compile once and adds its processor time in seconds to @p samples.
        /// @return False when the folder is not there or the compiler reports an error.
        bool take_sample(const CompileCase& compile, SushiSYCL::Compiler::ProcessRunner& runner,
                         const ProcessorClock& clock, std::vector<double>& samples)
        {
            std::error_code failure;
            std::filesystem::current_path(compile.directory, failure);
            if (failure)
            {
                return false;
            }
            const std::chrono::duration<double> before = clock.time();
            const SushiSYCL::Compiler::ProcessOutcome outcome = runner.run(compile.command);
            samples.push_back((clock.time() - before).count());
            return outcome.problem.empty() && outcome.exit_code == 0;
        }
    } // namespace

    bool time_compiles(const std::vector<CompileCase>& cases, std::size_t samples,
                       SushiSYCL::Compiler::ProcessRunner& runner, const ProcessorClock& clock,
                       std::ostream& out)
    {
        std::vector<std::vector<double>> times(cases.size());
        for (std::size_t round = 0; round < samples; ++round)
        {
            for (std::size_t place = 0; place < cases.size(); ++place)
            {
                if (!take_sample(cases[place], runner, clock, times[place]))
                {
                    out << cases[place].source << ' ' << cases[place].tree << " wrong\n";
                    return false;
                }
            }
        }
        out << "processor time, " << samples
            << " samples, the compiles in turn: median (least-most)\n";
        for (std::size_t place = 0; place < cases.size(); ++place)
        {
            std::ranges::sort(times[place]);
            out << cases[place].source << ' ' << cases[place].tree << ' ' << std::fixed
                << std::setprecision(2) << times[place][samples / 2] << " s ("
                << times[place].front() << '-' << times[place].back() << ")\n";
        }
        return true;
    }
} // namespace CompileTimeBenchmark
