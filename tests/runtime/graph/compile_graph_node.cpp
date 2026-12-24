/**************************************************************************/
/* compile_graph_node.cpp                                                 */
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
 * @file compile_graph_node.cpp
 * @brief Checks what a node holds before anybody has set it.
 * @author Mustafa Garip
 * @see tests/runtime/graph/README.md
 */

#include <SushiSYCL/graph/graph_node.hpp>

#include <type_traits>
#include <variant>

using namespace SushiSYCL::Runtime;

static_assert(std::is_same_v<std::variant_alternative_t<0, NodeCommand>, EmptyNode>,
              "A command nobody has set does nothing.");
static_assert(GraphNode{}.earlier_count == 0, "A node waits for nothing by itself.");
static_assert(std::is_same_v<decltype(KernelNode::launch), std::shared_ptr<const HeldLaunch>>,
              "Graphs share a kernel object, so none of them can change it.");
