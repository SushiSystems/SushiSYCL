/**************************************************************************/
/* benchmark_work_group_runner.cpp                                        */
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
 * @file benchmark_work_group_runner.cpp
 * @brief Measures the time of a work-item and of a barrier on one thread.
 * @author Mustafa Garip
 * @see tests/backend/work_group_runner/README.md
 */

#include <SushiSYCL/work_group_runner/work_group_runner.hpp>

#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <iomanip>
#include <iostream>

#include <SushiSYCL/target_contract/group_scope.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>
#include <SushiSYCL/target_host/host_target.hpp>

#include "group_runs.hpp"

using SushiSYCL::GroupScope;
using SushiSYCL::MemoryScope;
using SushiSYCL::WorkItemPlace;
using SushiSYCL::HostBackend::WorkGroupRunner;
using SushiSYCL::TargetHost::HostTarget;

namespace
{
    constexpr std::size_t K_WARM_UPS = 3;
    constexpr std::size_t K_SAMPLES = 15;
    constexpr std::uint64_t K_ITEMS_PER_SAMPLE = 262144;

    /// @brief Holds the quartiles of the samples, in nanoseconds per work-item.
    struct Measurement
    {
            double median = 0;      /**< Is the middle sample. */
            double lower = 0;       /**< Is the first quartile. */
            double upper = 0;       /**< Is the third quartile. */
            bool is_correct = true; /**< Says whether every work-item did its work. */
    };

    /// @brief Measures work-items that add to a number, and wait for the group @p barriers times.
    Measurement measure(WorkGroupRunner& runner, std::uint64_t group_size, std::uint64_t barriers)
    {
        std::array<double, K_SAMPLES> samples{};
        Measurement result;
        for (std::size_t sample = 0; sample < K_WARM_UPS + K_SAMPLES; ++sample)
        {
            std::uint64_t sum = 0;
            const auto start = std::chrono::steady_clock::now();
            run_groups(runner, {{1, 1, group_size}, K_ITEMS_PER_SAMPLE / group_size},
                       [&sum, barriers](const WorkItemPlace& place)
                       {
                           for (std::uint64_t barrier = 0; barrier < barriers; ++barrier)
                           {
                               ++sum;
                               HostTarget::barrier(GroupScope::WorkGroup, MemoryScope::WorkGroup);
                           }
                           sum += place.local[2];
                       });
            const std::chrono::duration<double, std::nano> time =
                std::chrono::steady_clock::now() - start;
            const std::uint64_t expected =
                K_ITEMS_PER_SAMPLE * barriers + K_ITEMS_PER_SAMPLE * (group_size - 1) / 2;
            result.is_correct = result.is_correct && sum == expected;
            if (sample >= K_WARM_UPS)
            {
                samples[sample - K_WARM_UPS] =
                    time.count() / static_cast<double>(K_ITEMS_PER_SAMPLE);
            }
        }
        std::ranges::sort(samples);
        result.lower = samples[K_SAMPLES / 4];
        result.median = samples[K_SAMPLES / 2];
        result.upper = samples[K_SAMPLES - 1 - K_SAMPLES / 4];
        return result;
    }

    /// @brief Prints one line, and the word `wrong` in place of the numbers after a wrong sum.
    /// @return Whether the sum was right.
    bool print(std::uint64_t group_size, std::uint64_t barriers, const Measurement& measured)
    {
        std::cout << "group_" << group_size << "_barriers_" << barriers << ' ';
        if (!measured.is_correct)
        {
            std::cout << "wrong\n";
            return false;
        }
        std::cout << std::fixed << std::setprecision(2) << measured.median << " ns per work-item ("
                  << measured.lower << "-" << measured.upper << ")\n";
        return true;
    }
} // namespace

int main()
{
    std::cout << K_SAMPLES << " samples of " << K_ITEMS_PER_SAMPLE << " work-items after "
              << K_WARM_UPS << " warm-ups, one thread: median (lower-upper quartile)\n";
    bool is_correct = true;
    WorkGroupRunner runner;
    for (const std::uint64_t group_size : {64, 256, 1024})
    {
        for (const std::uint64_t barriers : {0, 1, 4})
        {
            is_correct =
                print(group_size, barriers, measure(runner, group_size, barriers)) && is_correct;
        }
    }
    return is_correct ? 0 : 1;
}
