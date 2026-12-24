/**************************************************************************/
/* test_graph_nodes.cpp                                                   */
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
 * @file test_graph_nodes.cpp
 * @brief Tests how the nodes of a graph are filled in.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/graph_nodes.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>

#include "fake_vendor.hpp"

using namespace SushiSYCL::CudaInterface;

namespace
{
    /// @brief Holds a set, by the members both drivers' structures have.
    struct SetNode
    {
            void* destination = nullptr; /**< Is where the memory starts. */
            unsigned value = 0;          /**< Is the pattern. */
            unsigned element_size = 0;   /**< Counts the bytes of the pattern. */
            std::size_t width = 0;       /**< Counts the patterns. */
    };
} // namespace

TEST(Small_GraphNodes, KernelNodeNamesTheDimensionThatVariesFastestFirst)
{
    const std::array<std::byte, 2> object{};
    const auto launch = launch_over(object.data(), object.size());
    LaunchArgument argument(launch, FakeVendor::K_LAUNCH_END);
    const auto node = kernel_node<FakeKernelNode>(launch, argument);

    EXPECT_EQ(node.counts, (std::array<unsigned, 3>{3, 2, 1}));
    EXPECT_EQ(node.sizes, (std::array<unsigned, 3>{6, 5, 4}));
    EXPECT_EQ(node.shared_bytes, 7U);
    EXPECT_EQ(node.extra, argument.extra());
}

TEST(Small_GraphNodes, SetNodeCountsPatterns)
{
    std::array<std::byte, 8> memory{};
    const auto node = set_node<SetNode>({memory.data(), {0x0102, 2}, 4});

    EXPECT_EQ(node.destination, memory.data());
    EXPECT_EQ(node.value, 0x0102U);
    EXPECT_EQ(node.element_size, 2U);
    EXPECT_EQ(node.width, 4U);
}
