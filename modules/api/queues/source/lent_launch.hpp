/**************************************************************************/
/* lent_launch.hpp                                                        */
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
 * @file lent_launch.hpp
 * @brief Gives a launch the memory its kernel borrows, in a lane or in a graph.
 * @author Mustafa Garip
 * @see modules/api/queues/README.md
 */

#pragma once

#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/graph/graph_stream.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/usm/queue_scratch.hpp>

namespace SushiSYCL::Api
{
    /// @brief Gives the kernel object of @p request the memory it asks for.
    inline Status lend_scratch(const LaunchRequest& request, Runtime::QueueScratch& scratch)
    {
        if (request.scratch.place == nullptr)
        {
            return Status::Ok;
        }
        const Result<Runtime::ScratchBlock> block =
            scratch.reserve(request.scratch.size.counters, request.scratch.size.bytes);
        if (block)
        {
            request.scratch.place(request.argument, {block.value().counters, block.value().bytes});
        }
        return block.status();
    }

    /// @brief Notes in @p graph what the kernel of @p request asks for; the launch follows.
    inline Status lend_scratch(const LaunchRequest& request, Runtime::GraphStream& graph)
    {
        if (request.scratch.place != nullptr)
        {
            graph.lend(
                {request.scratch.size.counters, request.scratch.size.bytes,
                 [place = request.scratch.place](void* argument, const Runtime::ScratchBlock& block)
                 {
                     place(argument, {block.counters, block.bytes});
                 }});
        }
        return Status::Ok;
    }

    /// @brief Issues @p command, which launches the kernel of @p request, in @p lane with memory of
    /// @p scratch.
    template <typename Lane, typename Scratch, typename Issued>
    Status issue_lent(const LaunchRequest& request, Lane& lane, Scratch& scratch,
                      const Issued& command)
    {
        const Status lent = lend_scratch(request, scratch);
        return lent == Status::Ok ? lane.issue(command) : lent;
    }
} // namespace SushiSYCL::Api
