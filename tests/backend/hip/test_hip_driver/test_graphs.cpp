/**************************************************************************/
/* test_graphs.cpp                                                        */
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
 * @file test_graphs.cpp
 * @brief Tests the graphs the HIP backend gives to HIP, over a runtime that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_driver.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "fake_hip.hpp"

using namespace SushiSYCL::HipBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::Runtime::UpdateOutcome;

namespace
{
    /// @brief Opens a device of the fake runtime for each test.
    class Small_HipGraphs : public testing::Test
    {
        protected:
            /// @brief Returns a graph of @p first and @p second, which waits for it.
            static DriverGraph graph_of(DriverCommand first, DriverCommand second)
            {
                DriverGraph graph;
                graph.nodes = {{std::move(first), 0, 0}, {std::move(second), 0, 1}};
                graph.edges = {0};
                return graph;
            }

            std::array<std::byte, 64> bytes_{std::byte{1}, std::byte{2}};
            GpuDriver driver_ = open_hip_driver(fake_hip(), 0).value();
    };
} // namespace

TEST_F(Small_HipGraphs, SetInUnitsOfThePattern)
{
    const DriverGraph graph = graph_of(ByteSet{bytes_.data(), {7, 4}, 8}, std::monostate{});
    ASSERT_TRUE(driver_.graphs->build(graph));
    EXPECT_EQ(hip_record().set.value, 7U);
    EXPECT_EQ(hip_record().set.element_size, 4U);
    EXPECT_EQ(hip_record().set.width, 8U);
    EXPECT_EQ(hip_record().set.height, 1U);
}

TEST_F(Small_HipGraphs, CopyBytesAndRows)
{
    const DriverGraph graph = graph_of(RowCopy{bytes_.data(), 4, bytes_.data() + 32, 2, 1, 3},
                                       ByteCopy{bytes_.data() + 32, bytes_.data(), 16});
    ASSERT_TRUE(driver_.graphs->build(graph));
    EXPECT_EQ(hip_record().copy.source.pointer, bytes_.data() + 32);
    EXPECT_EQ(hip_record().copy.source.pitch, 2U);
    EXPECT_EQ(hip_record().copy.destination.pointer, bytes_.data());
    EXPECT_EQ(hip_record().copy.destination.pitch, 4U);
    EXPECT_EQ(hip_record().copy.extent, (std::array<std::size_t, 3>{1, 3, 1}));
    EXPECT_EQ(hip_record().copy.kind, K_COPY_BY_ADDRESS);
    EXPECT_EQ(hip_record().copied_bytes, 16U);
}

TEST_F(Small_HipGraphs, TakeANewCopyInPlace)
{
    const DriverGraph now =
        graph_of(ByteCopy{bytes_.data(), bytes_.data() + 32, 16}, std::monostate{});
    const DriverGraph next =
        graph_of(ByteCopy{bytes_.data() + 32, bytes_.data(), 32}, std::monostate{});
    const auto built = driver_.graphs->build(now).value();
    EXPECT_EQ(built->update(now, next), UpdateOutcome::Taken);
    EXPECT_EQ(hip_record().copied_bytes, 32U);
}

TEST_F(Small_HipGraphs, TakeANewSetInPlace)
{
    const DriverGraph now = graph_of(ByteSet{bytes_.data(), {7, 4}, 8}, std::monostate{});
    const DriverGraph next = graph_of(ByteSet{bytes_.data(), {9, 4}, 4}, std::monostate{});
    const auto built = driver_.graphs->build(now).value();
    ASSERT_EQ(built->update(now, next), UpdateOutcome::Taken);
    EXPECT_EQ(hip_record().set.value, 9U);
    EXPECT_EQ(hip_record().calls_of("graph_exec_memset_node_set_params"), 1U);
    EXPECT_EQ(hip_record().calls_of("graph_instantiate"), 1U);
}
