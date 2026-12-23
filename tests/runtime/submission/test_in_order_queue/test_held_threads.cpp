/**************************************************************************/
/* test_held_threads.cpp                                                  */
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
 * @file test_held_threads.cpp
 * @brief Tests a queue whose held commands another thread gives.
 * @author Mustafa Garip
 * @see tests/runtime/submission/README.md
 */

#include <SushiSYCL/submission/in_order_queue.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <thread>
#include <vector>

#include <SushiSYCL/submission/stream_commands.hpp>

#include "open_points.hpp"
#include "recorded_queue.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Medium_InOrderQueueThreads, KeepTheOrderWhileAnotherThreadReachesThePoints)
{
    constexpr std::size_t K_POINTS = 500;
    RecordingContext context;
    const auto queue = queue_of(context);
    std::vector<HostPoint> points;
    std::vector<Mark> marks;
    for (std::size_t made = 0; made < K_POINTS; ++made)
    {
        points.push_back(open_point());
        marks.push_back(points.back().mark());
    }
    std::vector<std::string> expected;
    {
        const std::jthread reaching(
            [&points]
            {
                for (HostPoint& point : points)
                {
                    point.reach(Status::Ok);
                }
            });
        std::size_t size = 0;
        for (const Mark& mark : marks)
        {
            queue->after(mark);
            for (int command = 0; command < 3; ++command)
            {
                ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, ++size}), Status::Ok);
                expected.push_back("copy " + std::to_string(size));
            }
        }
        ASSERT_EQ(queue->finish(), Status::Ok);
    }
    EXPECT_EQ(context.recording().calls, expected);
}

TEST(Medium_InOrderQueueThreads, WakeWhoeverWaitsForAHeldMark)
{
    RecordingContext context;
    const auto queue = queue_of(context);
    HostPoint point = open_point();
    queue->after(point.mark());
    const Mark mark = queue->mark().value();
    Status seen = Status::Ok;
    {
        const std::jthread waiting(
            [&mark, &seen]
            {
                seen = mark.wait();
            });
        point.reach(Status::HostTaskFailed);
    }
    EXPECT_EQ(seen, Status::HostTaskFailed);
}
