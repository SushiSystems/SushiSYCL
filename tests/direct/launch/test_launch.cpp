/**************************************************************************/
/* test_launch.cpp                                                        */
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
 * @file test_launch.cpp
 * @brief Tests how a kernel is launched through a receiver of commands.
 * @author Mustafa Garip
 * @see tests/direct/launch/README.md
 */

#include <SushiSYCL/launch/launch.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <string_view>
#include <vector>

#include <SushiSYCL/commands/kernel_needs.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/launch_options/cooperative.hpp>
#include <SushiSYCL/launch_options/dynamic_local.hpp>
#include <SushiSYCL/launch_shapes/range64.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

#include "../looped_commands.hpp"
#include "language_mode.hpp"

using SushiSYCL::Index64;
using SushiSYCL::Range64;
using SushiSYCL::Status;

/// @brief Names a kernel.
class NamedLaunch;

namespace
{
    /// @brief Spans @p global work-items in groups of @p local, and gives a kernel both indices.
    struct TestGroups
    {
            std::uint64_t global; /**< Counts the work-items. */
            std::uint64_t local;  /**< Counts those of a group. */

            constexpr SushiSYCL::WorkSize global_size() const
            {
                return {{1, 1, global}};
            }

            constexpr SushiSYCL::WorkSize local_size() const
            {
                return {{1, 1, local}};
            }

            constexpr SushiSYCL::WorkSize group_counts() const
            {
                return {{1, 1, global / local}};
            }

            template <typename Kernel>
            auto run_item(const Kernel& kernel, const SushiSYCL::WorkItemPlace& place) const
                -> decltype(kernel(place.group[2], place.local[2]))
            {
                return kernel(place.group[2], place.local[2]);
            }
    };

    /// @brief Does nothing; its needs below say that its groups wait for each other.
    struct WaitsForOtherGroups
    {
            void operator()(std::uint64_t, std::uint64_t) const
            {
            }
    };

    /// @brief Runs in groups of 4 work-items with sub-groups of 16.
    struct FixedSizes
    {
            void operator()(std::uint64_t, std::uint64_t) const
            {
            }
    };

    /// @brief Does nothing with the index of a plain range.
    struct IgnoresIndex
    {
            void operator()(Index64<1>) const
            {
            }
    };

    /// @brief Takes the same commands as `LoopedCommands` and is another type.
    struct OtherCommands : LoopedCommands
    {
    };
} // namespace

/// @brief Says what `FixedSizes` asks for.
template <>
struct SushiSYCL::KernelNeeds<FixedSizes>
{
        static constexpr GroupNeeds K_GROUPS{1, {{1, 1, 4}}, {{0, 0, 0}}, 0};
        static constexpr DeviceNeeds K_DEVICE{16, nullptr, 0};
};

/// @brief Says that the groups of `WaitsForOtherGroups` wait for each other.
template <>
struct SushiSYCL::KernelNeeds<WaitsForOtherGroups>
{
        static constexpr GroupNeeds K_GROUPS{0, {{0, 0, 0}}, {{0, 0, 0}}, 0, true};
        static constexpr DeviceNeeds K_DEVICE{};
};

TEST(Small_Launch, SY_IN_MODE(RunsTheKernelOncePerItem))
{
    LoopedCommands commands;
    std::vector<int> runs(2 * 3 * 4, 0);
    int* const run = runs.data();
    const Status status = SushiSYCL::launch(commands, Range64(2, 3, 4),
                                            [run](Index64<3> index)
                                            {
                                                ++run[(index[0] * 3 + index[1]) * 4 + index[2]];
                                            });
    EXPECT_EQ(status, Status::Ok);
    EXPECT_EQ(commands.launches, 1);
    EXPECT_EQ(runs, std::vector<int>(2 * 3 * 4, 1));
}

TEST(Small_Launch, SY_IN_MODE(NamesTheKernelAsTheProgramAsks))
{
    LoopedCommands commands;
    // The last of two groups of 256 has work-items past the end of this range.
    ASSERT_EQ(SushiSYCL::launch<NamedLaunch>(commands, Range64(257), IgnoresIndex{}), Status::Ok);
    EXPECT_EQ(std::string_view(commands.last.kernel->name), "_ZTS11NamedLaunch");
}

TEST(Small_Launch, SY_IN_MODE(TakesTheFormWithoutAnEndForARangeThatFillsItsGroups))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch<NamedLaunch>(commands, Range64(512), IgnoresIndex{}), Status::Ok);
    EXPECT_EQ(std::string_view(commands.last.kernel->name),
              "_ZTSN9SushiSYCL9FullRangeI11NamedLaunchEE");
}

TEST(Small_Launch, SY_IN_MODE(GivesTwoKernelsWithoutANameDifferentSymbols))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::Ok);
    const std::string_view first = commands.last.kernel->name;
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::Ok);
    EXPECT_NE(first, commands.last.kernel->name);
}

TEST(Small_Launch, SY_IN_MODE(LaunchesOneKernelThroughReceiversOfTwoTypes))
{
    LoopedCommands commands;
    OtherCommands others;
    int runs = 0;
    const auto kernel = [count = &runs](Index64<1>)
    {
        ++*count;
    };
    ASSERT_EQ(SushiSYCL::launch(commands, Range64(3), kernel), Status::Ok);
    ASSERT_EQ(SushiSYCL::launch(others, Range64(4), kernel), Status::Ok);
    EXPECT_EQ(runs, 7);
}

TEST(Small_Launch, SY_IN_MODE(GivesNoCommandForAnEmptyShape))
{
    LoopedCommands commands;
    EXPECT_EQ(SushiSYCL::launch(commands, Range64(4, 0),
                                [](Index64<2>)
                                {
                                }),
              Status::Ok);
    EXPECT_EQ(commands.launches, 0);
}

TEST(Small_Launch, SY_IN_MODE(RunsTheWorkItemsOfItsGroups))
{
    LoopedCommands commands;
    std::vector<int> runs(12, 0);
    const Status status =
        SushiSYCL::launch(commands, TestGroups{12, 4},
                          [run = runs.data()](std::uint64_t group, std::uint64_t item)
                          {
                              ++run[group * 4 + item];
                          });
    EXPECT_EQ(status, Status::Ok);
    EXPECT_EQ(runs, std::vector<int>(12, 1));
}

TEST(Small_Launch, SY_IN_MODE(RefusesAGroupWithoutWorkItems))
{
    LoopedCommands commands;
    EXPECT_EQ(SushiSYCL::launch(commands, TestGroups{12, 0},
                                [](std::uint64_t, std::uint64_t)
                                {
                                }),
              Status::InvalidGroupSize);
    EXPECT_EQ(commands.launches, 0);
}

TEST(Small_Launch, SY_IN_MODE(RefusesGroupsTheKernelDoesNotTake))
{
    LoopedCommands commands;
    EXPECT_EQ(SushiSYCL::launch(commands, TestGroups{8, 2}, FixedSizes{}),
              Status::InvalidGroupSize);
    EXPECT_EQ(commands.launches, 0);
    EXPECT_EQ(SushiSYCL::launch(commands, TestGroups{8, 4}, FixedSizes{}), Status::Ok);
    EXPECT_EQ(commands.launches, 1);
}

TEST(Small_Launch, SY_IN_MODE(HandsOnWhatTheKernelAsksOfTheDevice))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch(commands, TestGroups{4, 4}, FixedSizes{}), Status::Ok);
    ASSERT_NE(commands.last.device_needs, nullptr);
    EXPECT_EQ(commands.last.device_needs->sub_group_size, 16U);
    ASSERT_EQ(SushiSYCL::launch(commands, TestGroups{4, 4},
                                [](std::uint64_t, std::uint64_t)
                                {
                                }),
              Status::Ok);
    EXPECT_EQ(commands.last.device_needs, nullptr);
}

TEST(Small_Launch, SY_IN_MODE(PassesItsOptionsOn))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch(
                  commands, TestGroups{4, 4},
                  [](std::uint64_t, std::uint64_t)
                  {
                  },
                  SushiSYCL::DynamicLocal<double>{3}),
              Status::Ok);
    EXPECT_EQ(commands.last.dynamic_local_size, 3 * sizeof(double));
}

TEST(Small_Launch, SY_IN_MODE(RunsGroupsAtOnceWhenTheKernelOrAnOptionAsksForIt))
{
    LoopedCommands commands;
    ASSERT_EQ(SushiSYCL::launch(commands, TestGroups{4, 4}, WaitsForOtherGroups{}), Status::Ok);
    EXPECT_TRUE(commands.last.runs_together);
    ASSERT_EQ(SushiSYCL::launch(commands, TestGroups{4, 4}, FixedSizes{}), Status::Ok);
    EXPECT_FALSE(commands.last.runs_together);
    ASSERT_EQ(SushiSYCL::launch(commands, TestGroups{4, 4}, FixedSizes{}, SushiSYCL::Cooperative{}),
              Status::Ok);
    EXPECT_TRUE(commands.last.runs_together);
}

TEST(Small_Launch, SY_IN_MODE(ReturnsWhatTheReceiverAnswered))
{
    LoopedCommands commands;
    commands.answer = Status::OutOfHostMemory;
    EXPECT_EQ(SushiSYCL::launch(commands, Range64(1),
                                [](Index64<1>)
                                {
                                }),
              Status::OutOfHostMemory);
}
