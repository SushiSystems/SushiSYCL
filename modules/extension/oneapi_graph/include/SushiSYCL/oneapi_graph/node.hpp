/**************************************************************************/
/* node.hpp                                                               */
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
 * @file node.hpp
 * @brief Declares `sycl::ext::oneapi::experimental::node`, a command of a graph.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <cstddef>
#include <functional>

#include <SushiSYCL/events/event.hpp>

namespace SushiSYCL::Api
{
    struct NodeAccess;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names a command of a graph; copies name the same one.
            class node
            {
                public:
                    node() = delete;

                    friend bool operator==(const node& left, const node& right) noexcept
                    {
                        return left.command_ == right.command_;
                    }

                    friend bool operator!=(const node& left, const node& right) noexcept
                    {
                        return !(left == right);
                    }

                private:
                    friend struct SushiSYCL::Api::NodeAccess;
                    friend struct std::hash<node>;

                    /// @brief Is named by @p command, the event the graph gave for it.
                    explicit node(event command) : command_(static_cast<event&&>(command))
                    {
                    }

                    event command_;
            };
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Joins the node of a graph with the event of its command.
    struct NodeAccess
    {
            using Node = sycl::ext::oneapi::experimental::node;

            /// @brief Returns the node of @p command.
            [[nodiscard]] static Node make(sycl::event command)
            {
                return Node(static_cast<sycl::event&&>(command));
            }

            /// @brief Returns the event of @p node, valid while the node lives.
            [[nodiscard]] static const sycl::event& event_of(const Node& node) noexcept
            {
                return node.command_;
            }
    };
} // namespace SushiSYCL::Api

/// @brief Hashes a node; equal ones have equal hashes.
template <>
struct std::hash<sycl::ext::oneapi::experimental::node>
{
        std::size_t operator()(const sycl::ext::oneapi::experimental::node& node) const noexcept
        {
            return std::hash<sycl::event>()(node.command_);
        }
};
