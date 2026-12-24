/**************************************************************************/
/* graph_node.hpp                                                         */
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
 * @file graph_node.hpp
 * @brief Declares GraphNode, one command of a graph and what it waits for.
 * @author Mustafa Garip
 * @see modules/runtime/graph/README.md
 */

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <variant>

#include <SushiSYCL/submission/held_launch.hpp>
#include <SushiSYCL/submission/stream_commands.hpp>
#include <SushiSYCL/usm/scratch_block.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Numbers the nodes of a graph in the order they were added.
    using NodeIndex = std::uint32_t;

    /// @brief Holds the memory a kernel of a graph borrows and how its object learns where it is.
    struct ScratchLoan
    {
            /// @brief Writes a block into the kernel object the first argument points to.
            using Place = std::function<void(void* argument, const ScratchBlock& block)>;

            std::uint64_t counters = 0; /**< Counts the counters, all 0 when the kernel begins. */
            std::uint64_t bytes = 0;    /**< Counts the bytes of any content. */
            Place place;                /**< Is empty for a kernel that borrows nothing. */
    };

    /// @brief Has no work; it ends when what it waits for has.
    struct EmptyNode
    {
    };

    /// @brief Launches a kernel.
    struct KernelNode
    {
            std::shared_ptr<const HeldLaunch> launch; /**< Owns a copy of the kernel object. */
            ScratchLoan scratch;                      /**< Is what the kernel borrows. */
    };

    /// @brief Holds the command of a node.
    using NodeCommand =
        std::variant<EmptyNode, KernelNode, CopyCommand, HeldStridedCopy, SetCommand>;

    /// @brief Holds one command of a graph and where the list of those it waits for is.
    struct GraphNode
    {
            NodeCommand command;             /**< Is what the node does. */
            std::uint32_t first_earlier = 0; /**< Is the place of its list in the graph's edges. */
            std::uint32_t earlier_count = 0; /**< Counts the nodes it waits for. */
    };
} // namespace SushiSYCL::Runtime
