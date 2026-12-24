/**************************************************************************/
/* launch_timing.cpp                                                      */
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
 * @file launch_timing.cpp
 * @brief Implements the samples of the paths and their quartiles.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#include "launch_timing.hpp"

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iomanip>
#include <ostream>
#include <string_view>

namespace LaunchBenchmark
{
    namespace
    {
        /// @brief Holds the samples of one path, in microseconds per launch.
        struct PathSamples
        {
                std::vector<double> call;     /**< Until the launches returned. */
                std::vector<double> finished; /**< Until they had ended. */
        };

        /// @brief Returns the microseconds per launch from @p start until now.
        double per_launch_since(std::chrono::steady_clock::time_point start, std::size_t launches)
        {
            const std::chrono::duration<double, std::micro> time =
                std::chrono::steady_clock::now() - start;
            return time.count() / static_cast<double>(launches);
        }

        /// @brief Adds one sample of @p launches launches of @p path to @p samples.
        bool take_sample(LaunchPath& path, std::size_t launches, PathSamples& samples)
        {
            bool is_taken = true;
            const auto start = std::chrono::steady_clock::now();
            for (std::size_t launch = 0; launch < launches; ++launch)
            {
                is_taken = path.launch() && is_taken;
            }
            const double call = per_launch_since(start, launches);
            const bool has_run = path.wait();
            samples.finished.push_back(per_launch_since(start, launches));
            samples.call.push_back(call);
            return is_taken && has_run;
        }

        /// @brief Prints the median and the quartiles of @p samples.
        void print_quartiles(std::ostream& out, std::string_view path, std::string_view what,
                             std::vector<double> samples)
        {
            std::ranges::sort(samples);
            const std::size_t quarter = samples.size() / 4;
            out << path << '_' << what << ' ' << std::fixed << std::setprecision(2)
                << samples[samples.size() / 2] << " us (" << samples[quarter] << '-'
                << samples[samples.size() - 1 - quarter] << ")\n";
        }
    } // namespace

    bool time_paths(const std::vector<std::unique_ptr<LaunchPath>>& paths,
                    const RunOptions& options, std::ostream& out)
    {
        std::vector<PathSamples> samples(paths.size());
        for (std::size_t round = 0; round < options.warm_ups + options.samples; ++round)
        {
            if (round == options.warm_ups)
            {
                samples.assign(paths.size(), {});
            }
            for (std::size_t place = 0; place < paths.size(); ++place)
            {
                if (!take_sample(*paths[place], options.launches, samples[place]))
                {
                    out << paths[place]->name() << " wrong\n";
                    return false;
                }
            }
        }
        out << options.samples << " samples of " << options.launches << " launches after "
            << options.warm_ups << " warm-ups, one group of " << options.group_size
            << ", the paths in turn: median (lower-upper quartile)\n";
        for (std::size_t place = 0; place < paths.size(); ++place)
        {
            print_quartiles(out, paths[place]->name(), "call", samples[place].call);
            print_quartiles(out, paths[place]->name(), "finished", samples[place].finished);
        }
        return true;
    }
} // namespace LaunchBenchmark
