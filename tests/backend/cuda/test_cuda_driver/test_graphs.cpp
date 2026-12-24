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
 * @brief Tests the graphs the CUDA backend gives to its driver, over a driver that runs nothing.
 * @author Mustafa Garip
 * @see tests/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_driver.hpp>

#include <gtest/gtest.h>

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

#include "fake_cuda.hpp"

using namespace SushiSYCL::CudaBackend;
using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;

namespace
{
    /// @brief Opens a device of the fake driver for each test.
    class Small_CudaGraphs : public testing::Test
    {
        protected:
            /// @brief Returns a launch of @p groups groups with the first bytes as its object.
            [[nodiscard]] GridLaunch launch_of(std::uint32_t groups) const
            {
                GridLaunch launch;
                launch.counts = {1, 2, groups};
                launch.sizes = {4, 5, 6};
                launch.argument = bytes_.data();
                launch.argument_size = 2;
                launch.dynamic_local_size = 7;
                return launch;
            }

            /// @brief Returns a graph of @p first and @p second, which waits for it.
            static DriverGraph graph_of(DriverCommand first, DriverCommand second)
            {
                DriverGraph graph;
                graph.nodes = {{std::move(first), 0, 0}, {std::move(second), 0, 1}};
                graph.edges = {0};
                return graph;
            }

            std::array<std::byte, 64> bytes_{std::byte{1}, std::byte{2}};
            std::unique_ptr<GpuDriver> driver_ = CudaDriver::open(fake_cuda(), 0).value();
    };
} // namespace

TEST_F(Small_CudaGraphs, HoldALaunchAndItsKernelObject)
{
    const DriverGraph graph = graph_of(launch_of(3), std::monostate{});
    const auto built = driver_->graphs()->build(graph).value();
    EXPECT_EQ(cuda_record().launch, (std::array<unsigned, 7>{3, 2, 1, 6, 5, 4, 7}));
    EXPECT_EQ(cuda_record().argument, (std::vector<std::byte>{std::byte{1}, std::byte{2}}));
    EXPECT_EQ(cuda_record().earlier, (std::vector<std::size_t>{0, 1}));
    EXPECT_EQ(built->launch(StreamHandle{}), Status::Ok);
    EXPECT_EQ(cuda_calls_of("graph_launch"), 1U);
    EXPECT_EQ(cuda_calls_of("launch_kernel"), 0U);
}

TEST_F(Small_CudaGraphs, SetInUnitsOfThePattern)
{
    const DriverGraph graph = graph_of(ByteSet{bytes_.data(), {7, 4}, 8}, std::monostate{});
    ASSERT_TRUE(driver_->graphs()->build(graph));
    EXPECT_EQ(cuda_record().set.value, 7U);
    EXPECT_EQ(cuda_record().set.element_size, 4U);
    EXPECT_EQ(cuda_record().set.width, 8U);
    EXPECT_EQ(cuda_record().set.height, 1U);
}

TEST_F(Small_CudaGraphs, TellWhereACopyStartsAndEnds)
{
    const auto device = static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(bytes_.data()));
    cuda_record().memory_types[device] = K_MEMORY_DEVICE;
    const DriverGraph graph = graph_of(RowCopy{bytes_.data(), 4, bytes_.data() + 32, 2, 1, 3},
                                       ByteCopy{bytes_.data() + 32, bytes_.data(), 16});
    const DriverGraph rows = graph_of(std::monostate{}, graph.nodes[0].command);
    ASSERT_TRUE(driver_->graphs()->build(rows));
    EXPECT_EQ(cuda_record().copy.source.type, K_MEMORY_HOST);
    EXPECT_EQ(cuda_record().copy.source.host, bytes_.data() + 32);
    EXPECT_EQ(cuda_record().copy.source.pitch, 2U);
    EXPECT_EQ(cuda_record().copy.destination.type, K_MEMORY_DEVICE);
    EXPECT_EQ(cuda_record().copy.destination.device, device);
    EXPECT_EQ(cuda_record().copy.destination.pitch, 4U);
    EXPECT_EQ(cuda_record().copy.width, 1U);
    EXPECT_EQ(cuda_record().copy.height, 3U);

    ASSERT_TRUE(driver_->graphs()->build(graph));
    EXPECT_EQ(cuda_record().copy.source.type, K_MEMORY_DEVICE);
    EXPECT_EQ(cuda_record().copy.width, 16U);
    EXPECT_EQ(cuda_record().copy.height, 1U);
    EXPECT_EQ(cuda_record().copy.depth, 1U);
}

TEST_F(Small_CudaGraphs, NeedANewGraphForACopyThatCrossesAnotherWay)
{
    const auto device = static_cast<CudaAddress>(reinterpret_cast<std::uintptr_t>(bytes_.data()));
    cuda_record().memory_types[device] = K_MEMORY_DEVICE;
    std::byte* const on_host = bytes_.data() + 32;
    const DriverGraph now = graph_of(ByteCopy{bytes_.data(), on_host, 16}, std::monostate{});
    const DriverGraph longer = graph_of(ByteCopy{bytes_.data(), on_host, 32}, std::monostate{});
    const DriverGraph back = graph_of(ByteCopy{on_host, bytes_.data(), 32}, std::monostate{});
    const auto built = driver_->graphs()->build(now).value();
    EXPECT_EQ(built->update(now, longer), Status::Ok);
    EXPECT_EQ(cuda_record().copy.width, 32U);
    EXPECT_EQ(built->update(longer, back), Status::Unsupported);
    EXPECT_EQ(cuda_calls_of("graph_exec_memcpy_node_set_params"), 1U);
}

TEST_F(Small_CudaGraphs, TakeANewLaunchAndANewSetInPlace)
{
    const DriverGraph now = graph_of(launch_of(3), ByteSet{bytes_.data(), {7, 4}, 8});
    const DriverGraph next = graph_of(launch_of(5), ByteSet{bytes_.data(), {9, 4}, 4});
    const auto built = driver_->graphs()->build(now).value();
    ASSERT_EQ(built->update(now, next), Status::Ok);
    EXPECT_EQ(cuda_record().launch[0], 5U);
    EXPECT_EQ(cuda_record().set.value, 9U);
    EXPECT_EQ(cuda_calls_of("graph_exec_kernel_node_set_params"), 1U);
    EXPECT_EQ(cuda_calls_of("graph_exec_memset_node_set_params"), 1U);
    EXPECT_EQ(cuda_calls_of("graph_instantiate"), 1U);
}

TEST_F(Small_CudaGraphs, NeedANewGraphForOtherRows)
{
    const RowCopy rows{bytes_.data(), 4, bytes_.data() + 32, 2, 2, 2};
    RowCopy more = rows;
    more.row_count = 3;
    const DriverGraph now = graph_of(rows, std::monostate{});
    const auto built = driver_->graphs()->build(now).value();
    EXPECT_EQ(built->update(now, graph_of(more, std::monostate{})), Status::Unsupported);
    EXPECT_EQ(built->update(now, now), Status::Ok);
}

TEST_F(Small_CudaGraphs, AreDestroyedWithWhatIsLaunched)
{
    ASSERT_TRUE(driver_->graphs()->build(graph_of(std::monostate{}, std::monostate{})));
    EXPECT_EQ(cuda_calls_of("graph_exec_destroy"), 1U);
    EXPECT_EQ(cuda_calls_of("graph_destroy"), 1U);
}
