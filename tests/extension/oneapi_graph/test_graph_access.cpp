/**************************************************************************/
/* test_graph_access.cpp                                                  */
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
 * @file test_graph_access.cpp
 * @brief Tests the calls a program makes into the library for a graph.
 * @author Mustafa Garip
 * @see tests/extension/oneapi_graph/README.md
 */

#include <SushiSYCL/oneapi_graph/graph_access.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/oneapi_graph/command_graph.hpp>
#include <SushiSYCL/oneapi_graph/graph_share.hpp>

using namespace SushiSYCL::Api;
using SushiSYCL::Status;

/// @brief Holds two graphs of the CPU and a queue of it.
class Medium_GraphAccess : public ::testing::Test
{
    protected:
        /// @brief Returns a new graph.
        GraphShare new_graph() const
        {
            const QueueShare nodes = queue_for_nodes(queue_.get_context(), queue_.get_device());
            SharedGraph* graph = nullptr;
            EXPECT_EQ(create_graph(*nodes.get(), graph), Status::Ok);
            return GraphShare(graph);
        }

        /// @brief Returns the library's queue.
        SharedQueue& queue() const noexcept
        {
            return *QueueAccess::share_of(queue_).get();
        }

        sycl::queue queue_{sycl::cpu_selector_v};
        GraphShare first_ = new_graph();
        GraphShare second_ = new_graph();
};

TEST_F(Medium_GraphAccess, LetsOneGraphRecordAQueueAtATime)
{
    ASSERT_EQ(start_recording(*first_.get(), queue()), Status::Ok);
    EXPECT_EQ(start_recording(*second_.get(), queue()), Status::GraphMisuse);
    EXPECT_EQ(stop_recording(*second_.get(), queue()), Status::GraphMisuse);
    ASSERT_EQ(stop_recording(*first_.get(), queue()), Status::Ok);
    EXPECT_EQ(start_recording(*second_.get(), queue()), Status::Ok);
    stop_every_recording(*second_.get());
    EXPECT_EQ(start_recording(*first_.get(), queue()), Status::Ok);
}

TEST_F(Medium_GraphAccess, UpdatesAnExecutableMadeForIt)
{
    SharedExecutable* executable = nullptr;
    ASSERT_EQ(finalize_graph(*first_.get(), true, executable), Status::Ok);
    const ExecutableShare kept(executable);
    EXPECT_EQ(update_executable(*executable, *second_.get()), Status::Ok);
}
