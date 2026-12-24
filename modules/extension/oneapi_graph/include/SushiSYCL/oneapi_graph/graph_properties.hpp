/**************************************************************************/
/* graph_properties.hpp                                                   */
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
 * @file graph_properties.hpp
 * @brief Declares the properties of graphs and of their nodes.
 * @author Mustafa Garip
 * @see modules/extension/oneapi_graph/README.md
 */

#pragma once

#include <type_traits>
#include <utility>
#include <vector>

#include <SushiSYCL/oneapi_graph/node.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/queues/graph_state.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::property
        {
            namespace graph
            {
                /// @brief Lets the graph that `finalize` returns take other commands later.
                class updatable
                {
                };
            } // namespace graph

            namespace node
            {
                /// @brief Runs a new node behind those it names.
                class depends_on
                {
                    public:
                        /// @brief Names @p earlier.
                        template <typename... Nodes,
                                  std::enable_if_t<
                                      (std::is_same_v<Nodes, experimental::node> && ...), int> = 0>
                        depends_on(Nodes... earlier) : earlier_{std::move(earlier)...}
                        {
                        }

                        /// @brief Names those of @p earlier.
                        depends_on(std::vector<experimental::node> earlier)
                            : earlier_(std::move(earlier))
                        {
                        }

                        /// @brief Returns the nodes.
                        [[nodiscard]] std::vector<experimental::node> get_dependencies() const
                        {
                            return earlier_;
                        }

                    private:
                        std::vector<experimental::node> earlier_;
                };
            } // namespace node
        } // namespace ext::oneapi::experimental::property

        template <>
        struct is_property<ext::oneapi::experimental::property::graph::updatable> : std::true_type
        {
        };

        template <>
        struct is_property_of<ext::oneapi::experimental::property::graph::updatable,
                              ext::oneapi::experimental::command_graph<
                                  ext::oneapi::experimental::graph_state::executable>>
            : std::true_type
        {
        };

        template <>
        struct is_property<ext::oneapi::experimental::property::node::depends_on> : std::true_type
        {
        };

        template <>
        struct is_property_of<ext::oneapi::experimental::property::node::depends_on,
                              ext::oneapi::experimental::node> : std::true_type
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl
