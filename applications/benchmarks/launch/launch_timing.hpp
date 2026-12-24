/**************************************************************************/
/* launch_timing.hpp                                                      */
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
 * @file launch_timing.hpp
 * @brief Declares how the paths are timed against each other and what is printed.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <iosfwd>
#include <memory>
#include <vector>

#include "launch_path.hpp"
#include "run_options.hpp"

namespace LaunchBenchmark
{
    /**
     * @brief Times @p paths in turn, as @p options say, and prints two lines for each on @p out.
     *
     * `<name>_call` is the time a launch takes to return, and `<name>_finished` the time per launch
     * until all of a sample have ended.
     *
     * @return Whether every launch was taken and ran.
     */
    [[nodiscard]] bool time_paths(const std::vector<std::unique_ptr<LaunchPath>>& paths,
                                  const RunOptions& options, std::ostream& out);
} // namespace LaunchBenchmark
