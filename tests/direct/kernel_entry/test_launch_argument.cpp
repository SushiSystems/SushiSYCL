/**************************************************************************/
/* test_launch_argument.cpp                                               */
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
 * @file test_launch_argument.cpp
 * @brief Tests that a launch argument calls its shape with the kernel and the indices.
 * @author Mustafa Garip
 * @see tests/direct/kernel_entry/README.md
 */

#include <SushiSYCL/kernel_entry/launch_argument.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

namespace
{
    /// @brief Gives the kernel the three indices as one number.
    struct AsOneNumber
    {
            template <typename Kernel>
            void run_item(const Kernel& kernel, std::uint64_t slice, std::uint64_t row,
                          std::uint64_t column) const
            {
                kernel(slice * 100 + row * 10 + column);
            }
    };

    /// @brief Is one work-item in every launch.
    struct OneItem
    {
            [[nodiscard]] constexpr SushiSYCL::WorkSize global_size() const
            {
                return {};
            }
    };

    /// @brief Has a size that each launch chooses.
    struct SomeItems
    {
            SushiSYCL::WorkSize size;

            [[nodiscard]] constexpr SushiSYCL::WorkSize global_size() const
            {
                return size;
            }
    };

    /// @brief Gives the kernel its place in the group and the group in the last dimension.
    struct AsPlaceInGroup
    {
            template <typename Kernel>
            auto run_item(const Kernel& kernel, const SushiSYCL::WorkItemPlace& place) const
                -> decltype(kernel(place.local[2]))
            {
                kernel(place.group[2] * 10 + place.local[2]);
            }
    };
} // namespace

static_assert(SushiSYCL::always_fills_range_groups<OneItem>());
static_assert(!SushiSYCL::always_fills_range_groups<SomeItems>());

TEST(Small_LaunchArgument, RunsItsKernelForTheItemAtTheIndices)
{
    std::uint64_t got = 0;
    const auto kernel = [&got](std::uint64_t number)
    {
        got = number;
    };
    const SushiSYCL::LaunchArgument<AsOneNumber, decltype(kernel)> argument{{}, kernel};
    argument(1, 2, 3);
    EXPECT_EQ(got, 123U);
}

TEST(Small_LaunchArgument, RunsItsKernelForTheWorkItemAtAPlace)
{
    std::uint64_t got = 0;
    const auto kernel = [&got](std::uint64_t number)
    {
        got = number;
    };
    const SushiSYCL::LaunchArgument<AsPlaceInGroup, decltype(kernel)> argument{{}, kernel};
    argument(SushiSYCL::WorkItemPlace{{0, 0, 4}, {0, 0, 2}});
    EXPECT_EQ(got, 42U);
}
