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

#include <cstddef>
#include <cstring>
#include <string>

#include <SushiSYCL/commands/is_commands.hpp>
#include <SushiSYCL/commands/launch_request.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

/// @brief Runs a kernel through the code the host pass made of it, and counts what it was given.
struct LoopedCommands
{
        SushiSYCL::Status answer = SushiSYCL::Status::Ok; /**< Answers each command. */
        SushiSYCL::LaunchRequest last; /**< Holds the last launch; its argument is gone. */
        int launches = 0;              /**< Counts the launches. */
        int sets = 0;                  /**< Counts the sets. */

        /// @brief Runs the kernel for each item, the last dimension fastest.
        SushiSYCL::Status launch(const SushiSYCL::LaunchRequest& request)
        {
            ++launches;
            last = request;
            const auto& counts = request.global_size.counts;
            request.kernel->host_kernel->run_range(
                request.argument,
                {{counts[0], counts[1], counts[2]}, 0, counts[0] * counts[1] * counts[2]});
            return answer;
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
};
