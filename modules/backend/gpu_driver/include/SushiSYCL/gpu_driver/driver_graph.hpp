/**************************************************************************/
/* driver_graph.hpp                                                       */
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
 * @file driver_graph.hpp
 * @brief Declares DriverGraph, a graph of commands a driver takes.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <span>
#include <variant>
#include <vector>

#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/gpu_driver/command_calls.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds a copy of bytes.
    struct ByteCopy
    {
            void* destination = nullptr;  /**< Points to the first byte written. */
            const void* source = nullptr; /**< Points to the first byte read. */
            std::size_t size = 0;         /**< Counts the bytes, more than none. */

            friend bool operator==(const ByteCopy&, const ByteCopy&) = default;
    };

    /// @brief Holds the writing of one element over and over.
    struct ByteSet
    {
            void* destination = nullptr; /**< Points to the first element. */
            Runtime::SetPattern pattern; /**< Holds the element. */
            std::size_t count = 0;       /**< Counts the elements, more than none. */

            friend bool operator==(const ByteSet&, const ByteSet&) = default;
    };

    /// @brief Holds the command of a node, or nothing for one without work.
    using DriverCommand = std::variant<std::monostate, GridLaunch, ByteCopy, RowCopy, ByteSet>;

    /// @brief Holds one command and where the list of the nodes it waits for is.
    struct DriverNode
    {
            DriverCommand command;           /**< Is what the node does. */
            std::uint32_t first_earlier = 0; /**< Is the place of its list in the graph's edges. */
            std::uint32_t earlier_count = 0; /**< Counts the nodes it waits for, each once. */

            friend bool operator==(const DriverNode&, const DriverNode&) = default;
    };

    /// @brief Holds nodes in an order they can run in; the kernel objects are somebody else's.
    struct DriverGraph
    {
            std::vector<DriverNode> nodes;    /**< Lists the nodes. */
            std::vector<std::uint32_t> edges; /**< Holds the lists of the nodes they wait for. */

            /// @brief Returns the places of the nodes that @p node waits for.
            [[nodiscard]] std::span<const std::uint32_t>
            earlier_than(const DriverNode& node) const noexcept
            {
                return std::span(edges).subspan(node.first_earlier, node.earlier_count);
            }
    };
} // namespace SushiSYCL::GpuBackend
