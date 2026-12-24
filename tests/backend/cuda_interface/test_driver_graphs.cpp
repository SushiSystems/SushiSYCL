/**************************************************************************/
/* test_driver_graphs.cpp                                                 */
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
 * @file test_driver_graphs.cpp
 * @brief Tests what a graph of the driver holds and which of its nodes change in place.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_graphs.hpp>

#include <array>
#include <cstddef>
#include <utility>
#include <variant>
#include <vector>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Status;
using SushiSYCL::CudaInterface::LaunchedNode;
using SushiSYCL::CudaInterface::NodePlace;
using SushiSYCL::Runtime::UpdateOutcome;

namespace
{
    /// @brief Adds copies and sets that do nothing to the shared graphs.
    class FakeGraphs final : public SushiSYCL::CudaInterface::DriverGraphs<FakeVendor>
    {
        public:
            /// @brief Calls the driver through @p device.
            explicit FakeGraphs(std::shared_ptr<const FakeDevice> device) noexcept
                : DriverGraphs(std::move(device))
            {
            }

        private:
            Status add(const NodePlace& /*place*/, const ByteCopy& /*copy*/) override
            {
                return Status::Ok;
            }

            Status add(const NodePlace& /*place*/, const RowCopy& /*rows*/) override
            {
                return Status::Ok;
            }

            Status add(const NodePlace& /*place*/, const ByteSet& /*set*/) override
            {
                return Status::Ok;
            }

            Status change(const LaunchedNode& /*place*/, const ByteCopy& /*copy*/) override
            {
                return Status::Ok;
            }

            Status change(const LaunchedNode& /*place*/, const ByteSet& /*set*/) override
            {
                return Status::Ok;
            }
    };

    /// @brief Opens a device of the fake vendor for each test.
    class Small_DriverGraphs : public Small_CudaInterface
    {
        protected:
            /// @brief Returns a launch of the first two bytes.
            [[nodiscard]] GridLaunch launch() const
            {
                return launch_over(bytes_.data(), 2);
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
            FakeGraphs graphs_{device_};
    };
} // namespace

TEST_F(Small_DriverGraphs, HoldALaunchAndItsKernelObject)
{
    const auto built = graphs_.build(graph_of(launch(), std::monostate{})).value();
    EXPECT_EQ(fake_record().launch, K_FASTEST_FIRST);
    EXPECT_EQ(fake_record().argument, (std::vector<std::byte>{std::byte{1}, std::byte{2}}));
    EXPECT_EQ(fake_record().earlier, (std::vector<std::size_t>{0, 1}));

    EXPECT_EQ(built->launch(StreamHandle{}), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("graph_launch"), 1U);
    EXPECT_EQ(fake_record().calls_of("launch_kernel"), 0U);
}

TEST_F(Small_DriverGraphs, TakeANewLaunchInPlace)
{
    const DriverGraph now = graph_of(launch(), std::monostate{});
    GridLaunch more = launch();
    more.counts = {1, 2, 5};
    const auto built = graphs_.build(now).value();

    ASSERT_EQ(built->update(now, graph_of(more, std::monostate{})), UpdateOutcome::Taken);
    EXPECT_EQ(fake_record().launch[0], 5U);
    EXPECT_EQ(fake_record().calls_of("graph_exec_kernel_node_set_params"), 1U);
    EXPECT_EQ(fake_record().calls_of("graph_instantiate"), 1U);
}

TEST_F(Small_DriverGraphs, NeedANewGraphForOtherRows)
{
    const RowCopy rows{bytes_.data(), 4, bytes_.data() + 32, 2, 2, 2};
    RowCopy more = rows;
    more.row_count = 3;
    const DriverGraph now = graph_of(rows, std::monostate{});
    const auto built = graphs_.build(now).value();

    EXPECT_EQ(built->update(now, graph_of(more, std::monostate{})), UpdateOutcome::Untaken);
    EXPECT_EQ(built->update(now, now), UpdateOutcome::Taken);
}

TEST_F(Small_DriverGraphs, AreDestroyedWithWhatIsLaunched)
{
    ASSERT_TRUE(graphs_.build(graph_of(std::monostate{}, std::monostate{})));
    EXPECT_EQ(fake_record().calls_of("graph_exec_destroy"), 1U);
    EXPECT_EQ(fake_record().calls_of("graph_destroy"), 1U);
}
