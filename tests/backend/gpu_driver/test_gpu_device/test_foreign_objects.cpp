/**************************************************************************/
/* test_foreign_objects.cpp                                               */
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
 * @file test_foreign_objects.cpp
 * @brief Tests that a GPU refuses the streams, markers and contexts of another backend.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <gtest/gtest.h>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/external_resources/external_semaphore.hpp>
#include <SushiSYCL/graph/graph_capability.hpp>
#include <SushiSYCL/group_progress/cooperative_launch.hpp>
#include <SushiSYCL/peer_access/peer_access.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/usm/ordered_memory.hpp>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    using Calls = std::vector<std::string>;

    /// @brief Opens a GPU and a context of another backend for each test.
    class Small_GpuForeignObjects : public testing::Test
    {
        protected:
            DriverRecord record_;
            std::unique_ptr<Context> context_ = open_recorded(record_);
            SushiSYCL::RecordingBackend::RecordingContext other_;
            std::unique_ptr<Stream> foreign_stream_ = other_.create_stream().value();
            std::unique_ptr<Marker> foreign_marker_ =
                other_.create_marker(MarkerTiming::Timed).value();
    };
} // namespace

TEST_F(Small_GpuForeignObjects, NeverReachTheDriverAsMarkers)
{
    const std::unique_ptr<Stream> stream = context_->create_stream().value();
    const std::unique_ptr<Marker> marker = context_->create_marker(MarkerTiming::Timed).value();
    record_.calls.clear();
    EXPECT_EQ(stream->wait_for(*foreign_marker_), Status::ForeignObject);
    EXPECT_EQ(stream->record(*foreign_marker_), Status::ForeignObject);
    EXPECT_EQ(marker->elapsed_since(*foreign_marker_).status(), Status::ForeignObject);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_GpuForeignObjects, NeverReachTheDriverAsStreams)
{
    KernelLaunch launch;
    launch.global_range = {1, 1, 32};
    launch.local_range = {1, 1, 32};
    auto* const cooperation = context_->capability<CooperativeLaunchCapability>();
    auto* const semaphores = context_->capability<ExternalSemaphoreCapability>();
    record_.calls.clear();
    EXPECT_EQ(cooperation->launch(*foreign_stream_, launch), Status::ForeignObject);
    EXPECT_EQ(semaphores->wait(*foreign_stream_, ImportedSemaphore{1}, 1), Status::ForeignObject);
    EXPECT_EQ(semaphores->signal(*foreign_stream_, ImportedSemaphore{1}, 1), Status::ForeignObject);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_GpuForeignObjects, LeaveOrderedMemoryAllocated)
{
    const std::unique_ptr<Stream> stream = context_->create_stream().value();
    auto* const ordered = context_->capability<OrderedMemoryCapability>();
    EXPECT_EQ(ordered->allocate(*foreign_stream_, 16, 0).status(), Status::ForeignObject);
    void* const pointer = ordered->allocate(*stream, 16, 0).value();
    EXPECT_EQ(ordered->release(*foreign_stream_, pointer), Status::ForeignObject);
    EXPECT_EQ(ordered->release(*stream, pointer), Status::Ok);
}

TEST_F(Small_GpuForeignObjects, LaunchNoGraph)
{
    auto* const graphs = context_->capability<GraphCapability>();
    const Graph graph;
    const std::unique_ptr<ExecutableGraph> built = graphs->build(graph).value();
    record_.calls.clear();
    EXPECT_EQ(built->launch(*foreign_stream_), Status::ForeignObject);
    EXPECT_EQ(record_.calls, Calls{});
}

TEST_F(Small_GpuForeignObjects, AreNoPeers)
{
    auto* const peers = context_->capability<PeerAccessCapability>();
    EXPECT_FALSE(peers->can_reach(other_, PeerReach::Memory).value());
    EXPECT_EQ(peers->enable(other_).status(), Status::Unsupported);
    EXPECT_FALSE(peers->disable(other_).value());
}
