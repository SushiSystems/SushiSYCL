/**************************************************************************/
/* launch_path.hpp                                                        */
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
 * @file launch_path.hpp
 * @brief Declares one way to launch the empty kernel of the benchmark.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <string_view>

namespace LaunchBenchmark
{
    /// @brief Launches one group of an empty kernel on the device of the benchmark, time after time.
    class LaunchPath
    {
        public:
            virtual ~LaunchPath() = default;

            /// @brief Returns the name its results are printed under.
            [[nodiscard]] virtual std::string_view name() const noexcept = 0;

            /// @brief Launches the kernel once.
            /// @return Whether the launch was taken.
            [[nodiscard]] virtual bool launch() = 0;

            /// @brief Blocks the calling thread until every launch so far has ended.
            /// @return Whether all of them ran.
            [[nodiscard]] virtual bool wait() = 0;
    };
} // namespace LaunchBenchmark
