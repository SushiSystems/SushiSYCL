/**************************************************************************/
/* test_launch_timing.cpp                                                 */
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
 * @file test_launch_timing.cpp
 * @brief Tests how often a path is launched, in which order, and what is printed for it.
 * @author Mustafa Garip
 * @see tests/applications/benchmarks/launch/README.md
 */

#include "launch_timing.hpp"

#include <cstddef>
#include <memory>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include <gtest/gtest.h>

using LaunchBenchmark::LaunchPath;
using LaunchBenchmark::RunOptions;
using LaunchBenchmark::time_paths;

namespace
{
    /// @brief Writes down each call and refuses the launch number `refused`, counted from 1.
    class RecordingPath final : public LaunchPath
    {
        public:
            /// @brief Writes to @p calls, a letter per launch and a dot per wait.
            RecordingPath(char letter, std::string& calls, std::size_t refused = 0)
                : name_(1, letter), calls_(calls), refused_(refused)
            {
            }

            std::string_view name() const noexcept override
            {
                return name_;
            }

            bool launch() override
            {
                calls_ += name_;
                return ++launches_ != refused_;
            }

            bool wait() override
            {
                calls_ += '.';
                return true;
            }

        private:
            std::string name_;
            std::string& calls_;
            std::size_t refused_;
            std::size_t launches_ = 0;
    };

    /// @brief Returns the first word of each line of @p text.
    std::vector<std::string> first_words(const std::string& text)
    {
        std::vector<std::string> words;
        std::istringstream lines(text);
        for (std::string line; std::getline(lines, line);)
        {
            words.push_back(line.substr(0, line.find(' ')));
        }
        return words;
    }
} // namespace

TEST(Small_LaunchTiming, ThePathsTakeTurnsAndEachWaitsBehindItsLaunches)
{
    std::string calls;
    std::vector<std::unique_ptr<LaunchPath>> paths;
    paths.push_back(std::make_unique<RecordingPath>('a', calls));
    paths.push_back(std::make_unique<RecordingPath>('b', calls));
    std::ostringstream out;

    EXPECT_TRUE(time_paths(paths, RunOptions{2, 1, 3, 64}, out));

    EXPECT_EQ(calls, "aaa.bbb.aaa.bbb.aaa.bbb.");
}

TEST(Small_LaunchTiming, EachPathHasALineForTheCallAndOneForTheEnd)
{
    std::string calls;
    std::vector<std::unique_ptr<LaunchPath>> paths;
    paths.push_back(std::make_unique<RecordingPath>('a', calls));
    paths.push_back(std::make_unique<RecordingPath>('b', calls));
    std::ostringstream out;

    EXPECT_TRUE(time_paths(paths, RunOptions{5, 0, 1, 64}, out));

    EXPECT_EQ(first_words(out.str()),
              (std::vector<std::string>{"5", "a_call", "a_finished", "b_call", "b_finished"}));
}

TEST(Small_LaunchTiming, ARefusedLaunchEndsTheRunWithoutNumbers)
{
    std::string calls;
    std::vector<std::unique_ptr<LaunchPath>> paths;
    paths.push_back(std::make_unique<RecordingPath>('a', calls, 4));
    std::ostringstream out;

    EXPECT_FALSE(time_paths(paths, RunOptions{5, 0, 3, 64}, out));

    EXPECT_EQ(out.str(), "a wrong\n");
}
