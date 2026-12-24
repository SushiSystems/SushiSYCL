/**************************************************************************/
/* test_recording.cpp                                                     */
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
 * @file test_recording.cpp
 * @brief Tests graphs that queues record.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/command_graph.hpp>

#include <gtest/gtest.h>

#include <vector>

#include <SushiSYCL/oneapi_graph/graph_members.hpp>

#include "extension/thrown_code.hpp"

namespace experimental = sycl::ext::oneapi::experimental;
using experimental::command_graph;

/// @brief Holds an in-order queue and numbers its commands move.
class Medium_CommandGraphRecording : public ::testing::Test
{
    protected:
        /// @brief Gives @p queue a copy from @p source to @p destination.
        static sycl::event copy(sycl::queue& queue, const int& source, int& destination)
        {
            return queue.memcpy(&destination, &source, sizeof(int));
        }

        sycl::queue queue_{sycl::cpu_selector_v, sycl::property::queue::in_order{}};
        command_graph<> graph_{queue_};
        int first_ = 1;
        int second_ = 0;
        int third_ = 0;
};

TEST_F(Medium_CommandGraphRecording, KeepsTheOrderOfTheQueueAndRunsNothing)
{
    graph_.begin_recording(queue_);
    copy(queue_, first_, second_);
    copy(queue_, second_, third_);
    graph_.end_recording(queue_);
    queue_.wait();
    EXPECT_EQ(third_, 0);
    auto executable = graph_.finalize();
    queue_.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(third_, 1);
}

TEST_F(Medium_CommandGraphRecording, GivesCommandsToTheDeviceAgainAfterItsEnd)
{
    graph_.begin_recording(queue_);
    graph_.end_recording();
    copy(queue_, first_, second_).wait();
    EXPECT_EQ(second_, 1);
}

TEST_F(Medium_CommandGraphRecording, TakesSeveralQueuesAtOnce)
{
    sycl::queue other(queue_.get_context(), queue_.get_device());
    const std::vector<sycl::queue> both{queue_, other};
    graph_.begin_recording(both);
    const sycl::event earlier = copy(queue_, first_, second_);
    other.submit(
        [&](sycl::handler& group)
        {
            group.depends_on(earlier);
            group.memcpy(&third_, &second_, sizeof(int));
        });
    graph_.end_recording(both);
    auto executable = graph_.finalize();
    queue_.ext_oneapi_graph(executable).wait();
    EXPECT_EQ(third_, 1);
}

TEST_F(Medium_CommandGraphRecording, RefusesAQueueThatRecordsIntoAnotherGraph)
{
    command_graph<> other{queue_};
    graph_.begin_recording(queue_);
    const auto begin = [&]
    {
        other.begin_recording(queue_);
    };
    const auto end = [&]
    {
        other.end_recording(queue_);
    };
    EXPECT_EQ(thrown_code(begin), sycl::errc::invalid);
    EXPECT_EQ(thrown_code(end), sycl::errc::invalid);
}

TEST_F(Medium_CommandGraphRecording, RefusesWhatOnlyTheHostCouldDo)
{
    graph_.begin_recording(queue_);
    const auto run_host_task = [&]
    {
        queue_.submit(
            [](sycl::handler& group)
            {
                group.host_task(
                    []
                    {
                    });
            });
    };
    const auto wait_for_a_node = [&]
    {
        copy(queue_, first_, second_).wait();
    };
    const auto wait_for_the_queue = [&]
    {
        queue_.wait();
    };
    EXPECT_EQ(thrown_code(run_host_task), sycl::errc::invalid);
    EXPECT_EQ(thrown_code(wait_for_a_node), sycl::errc::invalid);
    EXPECT_EQ(thrown_code(wait_for_the_queue), sycl::errc::invalid);
}

TEST_F(Medium_CommandGraphRecording, RefusesALaunchOfAnotherGraph)
{
    command_graph<> other{queue_};
    auto executable = other.finalize();
    graph_.begin_recording(queue_);
    const auto launch = [&]
    {
        queue_.ext_oneapi_graph(executable);
    };
    EXPECT_EQ(thrown_code(launch), sycl::errc::invalid);
}

TEST_F(Medium_CommandGraphRecording, RefusesADependencyOutsideOfTheGraph)
{
    sycl::event outside = copy(queue_, first_, second_);
    outside.wait();
    graph_.begin_recording(queue_);
    const auto record = [&]
    {
        queue_.submit(
            [&](sycl::handler& group)
            {
                group.depends_on(outside);
                group.memcpy(&third_, &second_, sizeof(int));
            });
    };
    EXPECT_EQ(thrown_code(record), sycl::errc::invalid);
}

TEST(Medium_CommandGraph, SharesItsStateWithItsCopies)
{
    const sycl::queue queue(sycl::cpu_selector_v);
    command_graph<> graph{queue};
    command_graph<> copy = graph;
    EXPECT_EQ(copy, graph);
    EXPECT_NE(command_graph<>(queue), graph);
    static_cast<void>(copy.add());
    const experimental::node second = graph.add();
    EXPECT_NE(graph.add(), second);
    const auto executable = graph.finalize();
    EXPECT_NE(executable, graph.finalize());
}
