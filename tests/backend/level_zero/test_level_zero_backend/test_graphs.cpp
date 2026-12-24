/**************************************************************************/
/* test_graphs.cpp                                                        */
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
 * @file test_graphs.cpp
 * @brief Tests how a graph becomes command lists of Level Zero.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_backend.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <SushiLog/log/log_capture.hpp>
#include <SushiSYCL/graph/graph_capability.hpp>

#include "fake_level_zero.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Opens the fake GPU with one stream and a graph of a copy and a set for each test.
    class Small_LevelZeroGraphs : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const std::array<NodeIndex, 1> earlier{
                    graph_.add(CopyCommand{memory_.data(), memory_.data() + 32, 16}, {})};
                graph_.add(SetCommand{memory_.data(), {7, 4}, 4}, earlier);
                level_zero_record().calls.clear();
            }

            /// @brief Launches @p built @p count times.
            void launch(ExecutableGraph& built, int count)
            {
                for (int turn = 0; turn < count; ++turn)
                {
                    ASSERT_EQ(built.launch(*stream_), Status::Ok);
                }
            }

            std::array<std::byte, 64> memory_{};
            Graph graph_;
            std::unique_ptr<Context> context_ = open_fake_level_zero();
            std::unique_ptr<Stream> stream_ = context_->create_stream().value();
            GraphCapability* graphs_ = context_->capability<GraphCapability>();
    };
} // namespace

TEST_F(Small_LevelZeroGraphs, FillOneListThatRunsInOrder)
{
    ASSERT_TRUE(graphs_->build(graph_));
    EXPECT_EQ(level_zero_record().calls,
              (std::vector<std::string>{"list_create", "list_copy", "list_fill", "list_close",
                                        "list_destroy"}));
    EXPECT_EQ(level_zero_record().list.ordinal, level_zero_record().queue.ordinal);
    EXPECT_EQ(level_zero_record().list.flags, SushiSYCL::LevelZeroBackend::K_LIST_IN_ORDER);
}

TEST_F(Small_LevelZeroGraphs, GiveTheSameListAgainOnceItHasEnded)
{
    const auto built = graphs_->build(graph_).value();
    launch(*built, 3);
    EXPECT_EQ(level_zero_calls_of("list_append_lists"), 3U);
    EXPECT_EQ(level_zero_calls_of("list_create"), 1U);
}

TEST_F(Small_LevelZeroGraphs, GiveAnotherListWhileTheOthersRun)
{
    const auto built = graphs_->build(graph_).value();
    level_zero_record().is_slow = true;
    launch(*built, 4);
    EXPECT_EQ(level_zero_calls_of("list_create"), 4U);
    EXPECT_EQ(level_zero_calls_of("event_synchronize"), 0U);
}

TEST_F(Small_LevelZeroGraphs, WaitForTheOldestRunWhenEveryListRuns)
{
    const auto built = graphs_->build(graph_).value();
    level_zero_record().is_slow = true;
    launch(*built, 5);
    EXPECT_EQ(level_zero_calls_of("list_create"), 4U);
    EXPECT_EQ(level_zero_calls_of("event_synchronize"), 1U);
    EXPECT_EQ(level_zero_calls_of("list_append_lists"), 5U);
}

TEST_F(Small_LevelZeroGraphs, NeedANewGraphForNewCommands)
{
    const auto built = graphs_->build(graph_).value();
    EXPECT_EQ(built->update(graph_).value(), UpdateOutcome::Untaken);
}

TEST_F(Small_LevelZeroGraphs, DestroyAListThatCannotBeClosed)
{
    level_zero_record().failures["list_close"] = 0x70000002;
    const SushiLog::LogCapture capture;
    EXPECT_EQ(graphs_->build(graph_).status(), Status::OutOfHostMemory);
    EXPECT_EQ(level_zero_calls_of("list_create"), 1U);
    EXPECT_EQ(level_zero_calls_of("list_destroy"), 1U);
}

TEST(Small_LevelZeroDevice, OffersNoGraphsWithoutTheExtension)
{
    SushiSYCL::LevelZeroBackend::LevelZeroBackend backend = fake_level_zero_backend();
    level_zero_record().runs_lists = false;
    const std::unique_ptr<Context> context =
        backend.find_platforms().at(0).devices.at(0)->open_context().value();
    EXPECT_EQ(context->capability<GraphCapability>(), nullptr);
}
