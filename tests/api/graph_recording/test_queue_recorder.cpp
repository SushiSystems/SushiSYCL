/**************************************************************************/
/* test_queue_recorder.cpp                                                */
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
 * @file test_queue_recorder.cpp
 * @brief Tests what a recorded command waits for in each order.
 * @author Mustafa Garip
 * @see tests/api/graph_recording/README.md
 */

#include <SushiSYCL/graph_recording/queue_recorder.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <memory>
#include <vector>

#include <SushiSYCL/graph/graph_stream.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>

using SushiSYCL::Status;
using namespace SushiSYCL::Api;
using SushiSYCL::Runtime::CopyCommand;
using SushiSYCL::Runtime::Graph;
using SushiSYCL::Runtime::GraphStream;
using SushiSYCL::Runtime::NodeIndex;

namespace
{
    /// @brief Records copies into a graph of its own.
    class Recording final
    {
        public:
            /// @brief Records in the order @p order.
            explicit Recording(RecordedOrder order) : recorder_(graph_, order)
            {
            }

            /// @brief Records a copy behind @p earlier.
            /// @return What the recorder answers; `last` names the copy.
            template <typename... Tickets>
            Status copy_behind(const Tickets&... earlier)
            {
                const EventReference events[] = {{nullptr, {}}, {queue(), earlier}...};
                return recorder_.record(
                    [](GraphStream& stream)
                    {
                        return stream.issue(CopyCommand{nullptr, nullptr, 8});
                    },
                    {events, sizeof...(Tickets) + 1}, last);
            }

            /// @brief Records a copy behind @p earlier, which must not fail, and returns its name.
            template <typename... Tickets>
            EventTicket copy(const Tickets&... earlier)
            {
                EXPECT_EQ(copy_behind(earlier...), Status::Ok);
                return last;
            }

            /// @brief Records a barrier behind everything if @p is_behind_all, and returns its name.
            EventTicket block(bool is_behind_all)
            {
                EXPECT_EQ(recorder_.block(is_behind_all, {}, last), Status::Ok);
                return last;
            }

            /// @brief Returns the recorder.
            QueueRecorder& recorder() noexcept
            {
                return recorder_;
            }

            /// @brief Returns the graph as it is now.
            Graph graph() const
            {
                return graph_->copy();
            }

            /// @brief Returns the nodes that the one named @p ticket waits for.
            std::vector<NodeIndex> earlier_than(const EventTicket& ticket) const
            {
                const Graph graph = graph_->copy();
                const auto earlier = graph.earlier_than(graph.nodes()[node_of(ticket)]);
                return {earlier.begin(), earlier.end()};
            }

            EventTicket last; /**< Names the last command recorded. */

        private:
            /// @brief Returns a place that stands for the queue, which nobody calls.
            SushiSYCL::Api::SharedQueue* queue() noexcept
            {
                return reinterpret_cast<SushiSYCL::Api::SharedQueue*>(this);
            }

            std::shared_ptr<OpenGraph> graph_ = std::make_shared<OpenGraph>();
            QueueRecorder recorder_;
    };

    using Nodes = std::vector<NodeIndex>;
} // namespace

TEST(Small_QueueRecorder, ChainsTheCommandsOfAnInOrderQueue)
{
    Recording recording(RecordedOrder::Chain);
    static_cast<void>(recording.copy());
    static_cast<void>(recording.copy());
    EXPECT_EQ(recording.earlier_than(recording.copy()), (Nodes{1}));
}

TEST(Small_QueueRecorder, LetsCommandsOfAnOutOfOrderQueueWaitForWhatTheyName)
{
    Recording recording(RecordedOrder::Free);
    const EventTicket first = recording.copy();
    const EventTicket second = recording.copy();
    EXPECT_TRUE(recording.earlier_than(second).empty());
    EXPECT_EQ(recording.earlier_than(recording.copy(second, first, second)), (Nodes{0, 1}));
}

TEST(Small_QueueRecorder, PutsABarrierBehindTheCommandsNobodyWaitsForYet)
{
    Recording recording(RecordedOrder::Free);
    const EventTicket first = recording.copy();
    static_cast<void>(recording.copy(first));
    static_cast<void>(recording.copy());
    const EventTicket barrier = recording.block(true);
    EXPECT_EQ(recording.earlier_than(barrier), (Nodes{1, 2}));
    EXPECT_EQ(recording.earlier_than(recording.copy()), (Nodes{node_of(barrier)}));
}

TEST(Small_QueueRecorder, PutsABarrierBehindWhatItNamesAlone)
{
    Recording recording(RecordedOrder::Free);
    static_cast<void>(recording.copy());
    const EventTicket barrier = recording.block(false);
    EXPECT_TRUE(recording.earlier_than(barrier).empty());
    EXPECT_EQ(recording.earlier_than(recording.copy()), (Nodes{1}));
}

TEST(Small_QueueRecorder, AddsNoDependencyInAGraphBuiltNodeByNode)
{
    Recording recording(RecordedOrder::Explicit);
    static_cast<void>(recording.copy());
    EXPECT_TRUE(recording.earlier_than(recording.copy()).empty());
    EventTicket ticket;
    EXPECT_EQ(recording.recorder().block(true, {}, ticket), Status::GraphMisuse);
}

TEST(Small_QueueRecorder, RefusesADependencyThatIsNoNodeOfTheGraph)
{
    Recording recording(RecordedOrder::Free);
    Recording other(RecordedOrder::Free);
    const EventTicket foreign = other.copy();
    const EventTicket of_a_queue{1, 1, 0};
    EXPECT_EQ(recording.copy_behind(foreign), Status::GraphMisuse);
    EXPECT_EQ(recording.copy_behind(of_a_queue), Status::GraphMisuse);
    EXPECT_TRUE(recording.graph().nodes().empty());
}

TEST(Small_QueueRecorder, LeavesTheGraphAsItWasAfterAFailure)
{
    Recording recording(RecordedOrder::Chain);
    static_cast<void>(recording.copy());
    const Status given = recording.recorder().record(
        [](GraphStream& stream)
        {
            EXPECT_EQ(stream.issue(CopyCommand{nullptr, nullptr, 8}), Status::Ok);
            return Status::OutOfHostMemory;
        },
        {}, recording.last);
    EXPECT_EQ(given, Status::OutOfHostMemory);
    EXPECT_EQ(recording.graph().nodes().size(), 1U);
    EXPECT_EQ(recording.earlier_than(recording.copy()), (Nodes{0}));
}

TEST(Small_QueueRecorder, KnowsItsGraph)
{
    const auto graph = std::make_shared<OpenGraph>();
    const OpenGraph other;
    const QueueRecorder recorder(graph, RecordedOrder::Chain);
    EXPECT_TRUE(recorder.adds_to(*graph));
    EXPECT_FALSE(recorder.adds_to(other));
}
