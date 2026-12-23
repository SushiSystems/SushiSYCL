/**************************************************************************/
/* test_host_tasks.cpp                                                    */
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
 * @file test_host_tasks.cpp
 * @brief Tests work of the host behind marks and before queues.
 * @author Mustafa Garip
 * @see tests/runtime/host_tasks/README.md
 */

#include <SushiSYCL/host_tasks/host_tasks.hpp>

#include <gtest/gtest.h>

#include <array>
#include <atomic>
#include <cstddef>
#include <future>
#include <memory>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/submission/host_point.hpp>
#include <SushiSYCL/submission/in_order_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;
using SushiSYCL::RecordingBackend::RecordingContext;

TEST(Medium_HostTasks, RunTheirWorkOnAnotherThread)
{
    HostTasks tasks(2);
    std::thread::id seen;
    const Mark end = tasks
                         .run(
                             [&seen]
                             {
                                 seen = std::this_thread::get_id();
                                 return Status::Ok;
                             },
                             {})
                         .value();
    EXPECT_EQ(end.wait(), Status::Ok);
    EXPECT_NE(seen, std::thread::id());
    EXPECT_NE(seen, std::this_thread::get_id());
}

TEST(Medium_HostTasks, RunBehindTheirMarks)
{
    HostTasks tasks(2);
    HostPoint first = HostPoint::create({}).value();
    HostPoint second = HostPoint::create({}).value();
    std::atomic<bool> has_run = false;
    const Mark end = tasks
                         .run(
                             [&has_run]
                             {
                                 has_run = true;
                                 return Status::Ok;
                             },
                             {first.mark(), second.mark()})
                         .value();
    second.reach(Status::Ok);
    EXPECT_FALSE(has_run);
    EXPECT_FALSE(end.is_issued());
    first.reach(Status::Ok);
    EXPECT_EQ(end.wait(), Status::Ok);
    EXPECT_TRUE(has_run);
}

TEST(Medium_HostTasks, SkipWorkBehindAFailure)
{
    HostTasks tasks(1);
    HostPoint point = HostPoint::create({}).value();
    const auto witness = std::make_shared<int>(0);
    const Mark end = tasks
                         .run(
                             [witness]
                             {
                                 ++*witness;
                                 return Status::Ok;
                             },
                             {point.mark()})
                         .value();
    point.reach(Status::BackendFailure);
    EXPECT_EQ(end.wait(), Status::BackendFailure);
    EXPECT_EQ(*witness, 0);
    EXPECT_EQ(witness.use_count(), 1);
}

TEST(Medium_HostTasks, DestroyTheirWorkBeforeTheyEnd)
{
    HostTasks tasks(1);
    auto witness = std::make_shared<int>(0);
    const std::weak_ptr<int> seen = witness;
    const Mark end = tasks
                         .run(
                             [kept = std::move(witness)]
                             {
                                 return Status::HostTaskFailed;
                             },
                             {})
                         .value();
    EXPECT_EQ(end.wait(), Status::HostTaskFailed);
    EXPECT_TRUE(seen.expired());
}

TEST(Medium_HostTasks, HoldAQueueUntilTheyEnd)
{
    HostTasks tasks(1);
    RecordingContext context;
    const auto queue = InOrderQueue::create(context, 1, MarkerTiming::Untimed).value();
    std::promise<void> gate;
    const Mark end = tasks
                         .run(
                             [opened = gate.get_future()]
                             {
                                 opened.wait();
                                 return Status::Ok;
                             },
                             {queue->mark().value()})
                         .value();
    queue->after(end);
    ASSERT_EQ(queue->issue(CopyCommand{nullptr, nullptr, 4}), Status::Ok);
    EXPECT_EQ(context.recording().calls, std::vector<std::string>{"record 1"});
    gate.set_value();
    EXPECT_EQ(queue->finish(), Status::Ok);
    EXPECT_EQ(context.recording().calls, (std::vector<std::string>{"record 1", "copy 4"}));
}

TEST(Medium_HostTasks, RefuseToWaitForWhatIsBehindThem)
{
    HostTasks tasks(2);
    std::promise<Mark> behind;
    std::promise<Status> seen;
    const Mark first = tasks
                           .run(
                               [&behind, &seen]
                               {
                                   seen.set_value(behind.get_future().get().wait());
                                   return Status::Ok;
                               },
                               {})
                           .value();
    const Mark second = tasks
                            .run(
                                []
                                {
                                    return Status::Ok;
                                },
                                {first})
                            .value();
    behind.set_value(second);
    EXPECT_EQ(seen.get_future().get(), Status::SelfWait);
    EXPECT_EQ(second.wait(), Status::Ok);
}

TEST(Medium_HostTasks, KeepARandomOrderOverManyThreads)
{
    constexpr std::size_t K_TASKS = 1000;
    HostTasks tasks(8);
    std::array<bool, K_TASKS> has_run{};
    std::atomic<int> mistakes = 0;
    std::vector<Mark> ends;
    std::mt19937 random(20261223);
    for (std::size_t task = 0; task < K_TASKS; ++task)
    {
        std::vector<std::size_t> earlier;
        std::vector<Mark> behind;
        for (std::size_t edge = 0; task != 0 && edge < 3; ++edge)
        {
            earlier.push_back(random() % task);
            behind.push_back(ends[earlier.back()]);
        }
        ends.push_back(tasks
                           .run(
                               [&has_run, &mistakes, earlier, task]
                               {
                                   for (const std::size_t before : earlier)
                                   {
                                       mistakes += has_run[before] ? 0 : 1;
                                   }
                                   has_run[task] = true;
                                   return Status::Ok;
                               },
                               std::move(behind))
                           .value());
    }
    for (const Mark& end : ends)
    {
        ASSERT_EQ(end.wait(), Status::Ok);
    }
    EXPECT_EQ(mistakes, 0);
}
