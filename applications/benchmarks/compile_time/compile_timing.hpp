/**************************************************************************/
/* compile_timing.hpp                                                     */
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
 * @file compile_timing.hpp
 * @brief Declares the timing of compiles that take turns.
 * @author Mustafa Garip
 * @see applications/benchmarks/compile_time/README.md
 */

#pragma once

#include <cstddef>
#include <iosfwd>
#include <vector>

#include <SushiSYCL/driver/process_runner.hpp>

#include "compile_case.hpp"
#include "processor_clock.hpp"

namespace CompileTimeBenchmark
{
    /**
     * @brief Runs every one of @p cases @p samples times, in turn, and prints a line for each.
     *
     * The line holds the source, the tree, and the median and the range of the processor time. The
     * working directory of the process is that of the last compile afterwards.
     *
     * @return Whether every compile ended with 0.
     */
    [[nodiscard]] bool time_compiles(const std::vector<CompileCase>& cases, std::size_t samples,
                                     SushiSYCL::Compiler::ProcessRunner& runner,
                                     const ProcessorClock& clock, std::ostream& out);
} // namespace CompileTimeBenchmark
