/**************************************************************************/
/* recorded_device.hpp                                                    */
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
 * @file recorded_device.hpp
 * @brief Holds a device over a recording, its queues and the graphs a test makes for it.
 * @author Mustafa Garip
 * @see tests/api/shared_graphs/README.md
 */

#pragma once

#include <functional>

#include <SushiSYCL/events/queue_share.hpp>
#include <SushiSYCL/graph/graph.hpp>
#include <SushiSYCL/graph/graph_launch_command.hpp>
#include <SushiSYCL/graph_recording/queue_recorder.hpp>
#include <SushiSYCL/recording_backend/recording_context.hpp>
#include <SushiSYCL/shared_graphs/shared_executable.hpp>
#include <SushiSYCL/shared_queue/retired_objects.hpp>
#include <SushiSYCL/shared_queue/shared_queue.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/usm_heap.hpp>

/// @brief Is a device whose commands a test reads; its queues and graphs end before it.
class RecordedDevice final
{
        using QueueOrder = SushiSYCL::Api::QueueOrder;
        using QueueShare = SushiSYCL::Api::QueueShare;

    public:
        /// @brief Returns the device as queues know it.
        SushiSYCL::Api::QueueDevice device() noexcept
        {
            return {&context_, &heap_, 1, 0, {}, {}};
        }

        /// @brief Returns a new queue that runs its commands in @p order, or records alone if
        /// @p only_records.
        QueueShare queue(QueueOrder order, bool only_records = false)
        {
            return QueueShare(SushiSYCL::Api::SharedQueue::create(
                                  device(),
                                  {order, SushiSYCL::Runtime::MarkerTiming::Untimed, only_records},
                                  {nullptr,
                                   [](void*)
                                   {
                                   },
                                   nullptr},
                                  retired_)
                                  .value());
        }

        /// @brief Returns the context.
        SushiSYCL::RecordingBackend::RecordingContext& context() noexcept
        {
            return context_;
        }

        /// @brief Returns the answers and the calls of the context.
        SushiSYCL::RecordingBackend::Recording& recording() noexcept
        {
            return context_.recording();
        }

        /// @brief Returns where queues and graphs go when nobody holds them.
        SushiSYCL::Api::RetiredObjects& retired() noexcept
        {
            return retired_;
        }

    private:
        SushiSYCL::RecordingBackend::RecordingContext context_;
        SushiSYCL::Runtime::UsmHeap heap_{context_};
        SushiSYCL::Api::RetiredObjects retired_;
};

/// @brief Returns a graph of one copy of @p size bytes.
inline SushiSYCL::Runtime::Graph copy_graph(std::size_t size)
{
    SushiSYCL::Runtime::Graph graph;
    graph.add(SushiSYCL::Runtime::CopyCommand{nullptr, nullptr, size}, {});
    return graph;
}

/// @brief Returns a graph of one kernel that borrows a counter and 64 bytes.
inline SushiSYCL::Runtime::Graph borrowing_graph()
{
    static constexpr int K_KERNEL = 0;
    SushiSYCL::Runtime::KernelLaunch launch;
    launch.kernel = &K_KERNEL;
    launch.argument = &K_KERNEL;
    launch.argument_size = sizeof(K_KERNEL);
    launch.argument_alignment = alignof(int);
    const auto place = [](void*, const SushiSYCL::Runtime::ScratchBlock&)
    {
    };
    SushiSYCL::Runtime::Graph graph;
    graph.add(
        SushiSYCL::Runtime::KernelNode{
            std::make_shared<const SushiSYCL::Runtime::HeldLaunch>(launch), {1, 64, place}},
        {});
    return graph;
}

/// @brief Returns a function that gives the launch of a graph to @p queue.
inline SushiSYCL::Api::SharedExecutable::Issue issue_in(const SushiSYCL::Api::QueueShare& queue)
{
    return [&queue](const SushiSYCL::Runtime::GraphLaunchCommand& command,
                    const SushiSYCL::Api::Dependencies& behind, SushiSYCL::Api::EventTicket& ticket)
    {
        return queue.get()->issue(command, behind, ticket);
    };
}
