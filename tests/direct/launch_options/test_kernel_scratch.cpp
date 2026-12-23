/**************************************************************************/
/* test_kernel_scratch.cpp                                                */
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
 * @file test_kernel_scratch.cpp
 * @brief Tests that a kernel finds the memory its launch has borrowed.
 * @author Mustafa Garip
 * @see tests/direct/launch_options/README.md
 */

#include <SushiSYCL/launch_options/kernel_scratch.hpp>

#include <gtest/gtest.h>

#include <cstdint>

#include <SushiSYCL/launch/launch.hpp>
#include <SushiSYCL/launch_shapes/place_shape.hpp>
#include <SushiSYCL/target_contract/work_item_place.hpp>

#include "../looped_commands.hpp"
#include "language_mode.hpp"

namespace
{
    /// @brief Counts in its first counter and keeps a number in its bytes.
    struct CountingKernel
    {
            SushiSYCL::ScratchMemory memory; /**< Holds the borrowed memory. */
            std::uint64_t* kept;             /**< Gets what the bytes hold in the end. */

            void take_scratch(const SushiSYCL::ScratchMemory& lent)
            {
                memory = lent;
            }

            void operator()(const SushiSYCL::WorkItemPlace&) const
            {
                auto* const number = static_cast<std::uint64_t*>(memory.bytes);
                *number = ++memory.counters[0];
                *kept = *number;
            }
    };
} // namespace

TEST(Small_KernelScratch, SY_IN_MODE(IsInTheKernelObjectWhenItRuns))
{
    using SushiSYCL::PlaceShape;
    LoopedCommands commands;
    std::uint64_t kept = 0;
    const PlaceShape shape({{1, 1, 6}}, {{1, 1, 1}});
    const SushiSYCL::KernelScratch<PlaceShape, CountingKernel> scratch{{1, 8}};
    EXPECT_EQ(SushiSYCL::launch(commands, shape, CountingKernel{{}, &kept}, scratch),
              SushiSYCL::Status::Ok);
    EXPECT_EQ(kept, 6U);
    EXPECT_EQ(commands.last.scratch.size.counters, 1U);
    EXPECT_EQ(commands.last.scratch.size.bytes, 8U);
}
