/**************************************************************************/
/* looped_commands.hpp                                                    */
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
 * @file looped_commands.hpp
 * @brief Declares a receiver that runs each command at once on the calling thread.
 * @author Mustafa Garip
 * @see tests/direct/README.md
 */

#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/target_host/group_context.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>
#include <SushiSYCL/target_host/range_chunk.hpp>

/// @brief Runs a kernel through the code the host pass made of it, and counts what it was given.
struct LoopedCommands
{
        SushiSYCL::Status answer = SushiSYCL::Status::Ok; /**< Answers each command. */
        SushiSYCL::LaunchRequest last;       /**< Holds the last launch; its argument is gone. */
        std::vector<std::uint32_t> counters; /**< Lends each kernel its counters. */
        int launches = 0;                    /**< Counts the launches. */
        int sets = 0;                        /**< Counts the sets. */

        /// @brief Runs the kernel for each item, the last dimension fastest, group by group when it has
        /// work-groups; its work-items cannot wait for each other.
        SushiSYCL::Status launch(const SushiSYCL::LaunchRequest& request)
        {
            ++launches;
            last = request;
            lend_scratch(request);
            const auto& global = request.global_size.counts;
            const auto& local = request.local_size.counts;
            if (request.kernel->host_kernel->run_group == nullptr)
            {
                request.kernel->host_kernel->run_range(
                    request.argument,
                    {{global[0], global[1], global[2]}, 0, global[0] * global[1] * global[2]});
                return answer;
            }
            SushiSYCL::TargetHost::visit_chunk(
                {{global[0] / local[0], global[1] / local[1], global[2] / local[2]},
                 0,
                 global[0] / local[0] * (global[1] / local[1]) * (global[2] / local[2])},
                [&request, &local](std::uint64_t slice, std::uint64_t row, std::uint64_t column)
                {
                    SushiSYCL::TargetHost::GroupContext context;
                    const std::uint64_t group[3] = {slice, row, column};
                    for (int dimension = 0; dimension < 3; ++dimension)
                    {
                        context.group[dimension] = group[dimension];
                        context.local_range[dimension] = local[dimension];
                    }
                    context.item_count = local[0] * local[1] * local[2];
                    request.kernel->host_kernel->run_group(request.argument, context);
                });
            return answer;
        }

        /// @brief Gives the kernel object the memory it asks for, with new counters at 0.
        void lend_scratch(const SushiSYCL::LaunchRequest& request)
        {
            if (request.scratch.place != nullptr)
            {
                const auto& [counter_count, byte_count] = request.scratch.size;
                counters.resize(std::max<std::size_t>(counters.size(), counter_count), 0);
                lines_.resize(byte_count / sizeof(Line) + 1);
                request.scratch.place(request.argument, {counters.data(), lines_.data()});
            }
        }

        /// @brief Writes the element over and over.
        SushiSYCL::Status set(void* destination, SushiSYCL::SetElement element, std::size_t count)
        {
            ++sets;
            for (std::size_t index = 0; index < count; ++index)
            {
                std::memcpy(static_cast<char*>(destination) + index * element.size, &element.bits,
                            element.size);
            }
            return answer;
        }

    private:
        /// @brief Is a piece of memory with the alignment a kernel may count on.
        struct alignas(SushiSYCL::ScratchMemory::K_ALIGNMENT) Line
        {
                unsigned char bytes[SushiSYCL::ScratchMemory::K_ALIGNMENT]; /**< Holds anything. */
        };

        std::vector<Line> lines_;
};
