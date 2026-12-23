/**************************************************************************/
/* test_launch_reductions.cpp                                             */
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
 * @file test_launch_reductions.cpp
 * @brief Tests how a kernel with reductions over a range is launched.
 * @author Mustafa Garip
 * @see tests/api/reduction/README.md
 */

#include <SushiSYCL/reduction/launch_reductions.hpp>

#include <gtest/gtest.h>

#include <cstddef>
#include <cstdint>
#include <type_traits>
#include <vector>

#include <SushiSYCL/group_algorithms/function_objects.hpp>
#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/reduction/reduction.hpp>
#include <SushiSYCL/reduction/term_pack.hpp>

#include "direct/looped_commands.hpp"
#include "language_mode.hpp"

using namespace SushiSYCL::Api;

namespace
{
    /// @brief Runs kernels in a loop, as a device that wants up to 40 groups.
    struct DividedCommands
    {
            LoopedCommands looped; /**< Runs the kernels. */

            SushiSYCL::RangeDivision range_division() const
            {
                return {1, 40};
            }

            template <typename Name, typename Shape, typename Kernel, typename... Options>
            void run_kernel(const Shape& shape, const Kernel& kernel, const Options&... options)
            {
                EXPECT_EQ(SushiSYCL::launch<Name>(looped, shape, kernel, options...),
                          SushiSYCL::Status::Ok);
            }
    };

    /// @brief Adds 2 for each place of @p extent to 5 and counts the visits of each place.
    template <int Dimensions>
    long reduce_twos(DividedCommands& commands, sycl::range<Dimensions> extent,
                     std::vector<int>& visits)
    {
        long variable = 5;
        const auto sums = sycl::reduction(&variable, sycl::plus<>());
        launch_reductions<void>(
            commands, extent,
            [visit = visits.data()](sycl::item<Dimensions, false> item, auto& sum)
            {
                ++visit[item.get_linear_id()];
                sum += 2;
            },
            TermPack<std::remove_const_t<decltype(sums)>>(sums));
        return variable;
    }
} // namespace

TEST(Small_LaunchReductions, SY_IN_MODE(RunTheKernelOncePerPlaceInOneLaunch))
{
    DividedCommands commands;
    std::vector<int> visits(5 * 6 * 7, 0);
    EXPECT_EQ(reduce_twos(commands, sycl::range<3>(5, 6, 7), visits), 5 + 2 * 210);
    EXPECT_EQ(visits, std::vector<int>(visits.size(), 1));
    EXPECT_EQ(commands.looped.launches, 1);
    EXPECT_EQ(commands.looped.last.global_size.counts[2], 40U);
    EXPECT_EQ(commands.looped.counters,
              std::vector<std::uint32_t>(commands.looped.counters.size(), 0));
}

TEST(Small_LaunchReductions, SY_IN_MODE(MakeNoMoreGroupsThanThereArePlaces))
{
    DividedCommands commands;
    std::vector<int> visits(3, 0);
    EXPECT_EQ(reduce_twos(commands, sycl::range<1>(3), visits), 11);
    EXPECT_EQ(commands.looped.last.global_size.counts[2], 3U);
}

TEST(Small_LaunchReductions, SY_IN_MODE(FinishOverAnEmptyRange))
{
    DividedCommands commands;
    std::vector<int> visits;
    EXPECT_EQ(reduce_twos(commands, sycl::range<2>(0, 4), visits), 5);
    EXPECT_EQ(commands.looped.launches, 1);
}
