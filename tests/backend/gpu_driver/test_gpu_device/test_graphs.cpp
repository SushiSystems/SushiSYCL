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
 * @brief Tests how the graphs of the runtime reach a GPU's driver.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include <SushiLog/log/log_capture.hpp>

#include <SushiSYCL/graph/graph_capability.hpp>

#include "recorded_image.hpp"
#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Opens a device with one stream and one kernel for each test, and forgets the calls.
    class Small_GpuGraphs : public testing::Test
    {
        protected:
            void SetUp() override
            {
                const std::vector<const SushiSYCL::DeviceImage::Image*> images{&image_};
                kernel_ = context_->kernels().load({"kernel", nullptr, images}).value();
                record_.calls.clear();
            }

            /// @brief Returns a launch of @p groups groups of one item.
            [[nodiscard]] NodeCommand launch_of(std::uint64_t groups) const
            {
                KernelLaunch launch;
                launch.kernel = kernel_;
                launch.argument = &memory_;
                launch.argument_size = sizeof(int);
                launch.argument_alignment = alignof(int);
                launch.global_range = {1, 1, groups};
                launch.local_range = {1, 1, 1};
                return KernelNode{std::make_shared<const HeldLaunch>(launch), {}};
            }

            /// @brief Returns a copy of two slices of three rows that lie apart.
            [[nodiscard]] NodeCommand slices()
            {
                return HeldStridedCopy{
                    {memory_.data(), memory_.data() + 64, 4, 3, 2, 8, 32, 4, 12}};
            }

            /// @brief Returns a graph of @p first and a set of @p count elements behind it.
            [[nodiscard]] Graph graph_of(NodeCommand first, std::size_t count)
            {
                Graph graph;
                const std::array<NodeIndex, 1> earlier{graph.add(std::move(first), {})};
                graph.add(SetCommand{memory_.data(), {7, 4}, count}, earlier);
                return graph;
            }

            std::array<std::byte, 128> memory_{};
            DriverRecord record_;
            std::vector<std::string_view> codes_{"code"};
            SushiSYCL::DeviceImage::Image image_ = image_of(codes_);
            std::unique_ptr<Context> context_ = open_recorded(record_);
            std::unique_ptr<Stream> stream_ = context_->create_stream().value();
            KernelHandle kernel_ = nullptr;
    };
} // namespace

TEST_F(Small_GpuGraphs, GiveTheDriverEveryNodeOnceAndLaunchThemWithOneCall)
{
    const Graph graph = graph_of(launch_of(5), 4);
    const auto built = context_->capability<GraphCapability>()->build(graph).value();
    EXPECT_EQ(built->launch(*stream_), Status::Ok);
    EXPECT_EQ(built->launch(*stream_), Status::Ok);
    EXPECT_EQ(record_.calls, (Calls{"create_graph", "add_node launch 5", "add_node set 4 <1",
                                    "prepare", "launch_graph", "launch_graph"}));
}

TEST_F(Small_GpuGraphs, TurnACommandTheDriverSplitsIntoNodesOneBehindTheOther)
{
    const Graph graph = graph_of(slices(), 4);
    ASSERT_TRUE(context_->capability<GraphCapability>()->build(graph));
    record_.calls.resize(5);
    EXPECT_EQ(record_.calls, (Calls{"create_graph", "add_node rows 3", "add_node rows 3 <1",
                                    "add_node set 4 <2", "prepare"}));
}

TEST_F(Small_GpuGraphs, KeepTheOrderAcrossACommandWithoutWork)
{
    const Graph graph = graph_of(CopyCommand{memory_.data(), memory_.data() + 64, 0}, 4);
    ASSERT_TRUE(context_->capability<GraphCapability>()->build(graph));
    record_.calls.resize(3);
    EXPECT_EQ(record_.calls, (Calls{"create_graph", "add_node nothing", "add_node set 4 <1"}));
}

TEST_F(Small_GpuGraphs, RefuseALaunchTheDriverDoesNotTake)
{
    const SushiLog::LogCapture capture;
    // The recording driver takes 1,000 groups.
    EXPECT_EQ(context_->capability<GraphCapability>()->build(graph_of(launch_of(1001), 4)).status(),
              Status::Unsupported);
    EXPECT_EQ(record_.calls, Calls{});
    EXPECT_EQ(capture.records().size(), 1U);
}

TEST_F(Small_GpuGraphs, TakeNewCommandsInPlace)
{
    const Graph graph = graph_of(launch_of(5), 4);
    const auto built = context_->capability<GraphCapability>()->build(graph).value();
    record_.calls.clear();
    const Graph second = graph_of(launch_of(6), 4);
    ASSERT_EQ(built->update(second).value(), UpdateOutcome::Taken);
    const Graph third = graph_of(launch_of(7), 8);
    ASSERT_EQ(built->update(third).value(), UpdateOutcome::Taken);
    EXPECT_EQ(record_.calls,
              (Calls{"replace 1 launch 6", "replace 1 launch 7", "replace 2 set 8"}));
}

TEST_F(Small_GpuGraphs, NeedANewObjectForACopyOfAnotherShape)
{
    const Graph graph = graph_of(slices(), 4);
    const auto built = context_->capability<GraphCapability>()->build(graph).value();
    record_.calls.clear();
    HeldStridedCopy one_slice = std::get<HeldStridedCopy>(slices());
    one_slice.copy.slice_count = 1;
    EXPECT_EQ(built->update(graph_of(one_slice, 4)).value(), UpdateOutcome::Untaken);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_GpuGraphs, StayAsTheyWereAfterCommandsTheDriverDoesNotTake)
{
    const Graph graph = graph_of(launch_of(5), 4);
    const auto built = context_->capability<GraphCapability>()->build(graph).value();
    record_.calls.clear();
    const SushiLog::LogCapture capture;
    EXPECT_EQ(built->update(graph_of(launch_of(1001), 4)).status(), Status::Unsupported);
    const Graph next = graph_of(launch_of(6), 4);
    EXPECT_EQ(built->update(next).value(), UpdateOutcome::Taken);
    EXPECT_EQ(record_.calls, Calls{"replace 1 launch 6"});
}

TEST(Small_GpuDevice, OffersGraphsOnlyWhenTheDriverRunsThem)
{
    DriverRecord record;
    record.has_graphs = false;
    EXPECT_EQ(open_recorded(record)->capability<GraphCapability>(), nullptr);
}
