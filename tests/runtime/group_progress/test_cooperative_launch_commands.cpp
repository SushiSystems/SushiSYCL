/**************************************************************************/
/* test_cooperative_launch_commands.cpp                                   */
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
 * @file test_cooperative_launch_commands.cpp
 * @brief Checks what a command that launches groups together gives its capability.
 * @author Mustafa Garip
 * @see tests/runtime/group_progress/README.md
 */

#include <SushiSYCL/group_progress/cooperative_launch_commands.hpp>

#include <gtest/gtest.h>

#include <memory>

#include <SushiSYCL/recording_backend/recording_context.hpp>

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    /// @brief Remembers the last launch and what its kernel object held.
    class RememberingCooperation final : public CooperativeLaunchCapability
    {
        public:
            SushiSYCL::Result<std::uint64_t> most_groups(const KernelLaunch&) override
            {
                return std::uint64_t{4};
            }

            Status launch(Stream& stream, const KernelLaunch& launch) override
            {
                last_stream = &stream;
                last_argument = launch.argument;
                last_value = *static_cast<const int*>(launch.argument);
                return answer;
            }

            Status answer = Status::Ok;          /**< Answers every launch. */
            Stream* last_stream = nullptr;       /**< Is the stream of the last one. */
            const void* last_argument = nullptr; /**< Is where its kernel object was. */
            int last_value = 0;                  /**< Is what that held. */
    };

    /// @brief Returns a launch whose kernel object is @p argument.
    KernelLaunch launch_of(const int& argument)
    {
        KernelLaunch launch;
        launch.argument = &argument;
        launch.argument_size = sizeof argument;
        launch.argument_alignment = alignof(int);
        launch.global_range = {1, 1, 8};
        launch.local_range = {1, 1, 2};
        return launch;
    }
} // namespace

TEST(Small_CooperativeLaunchCommand, GivesTheLaunchOfItsCallerToTheCapability)
{
    SushiSYCL::RecordingBackend::RecordingContext context;
    const std::unique_ptr<Stream> stream = context.create_stream().value();
    RememberingCooperation cooperation;
    const int argument = 7;
    const KernelLaunch launch = launch_of(argument);
    EXPECT_EQ((CooperativeLaunchCommand{cooperation, launch}.run(*stream)), Status::Ok);
    EXPECT_EQ(cooperation.last_stream, stream.get());
    EXPECT_EQ(cooperation.last_argument, &argument);
    cooperation.answer = Status::OutOfHostMemory;
    EXPECT_EQ((CooperativeLaunchCommand{cooperation, launch}.run(*stream)),
              Status::OutOfHostMemory);
}

TEST(Small_CooperativeLaunchCommand, KeepsTheKernelObjectWhenItIsHeld)
{
    SushiSYCL::RecordingBackend::RecordingContext context;
    const std::unique_ptr<Stream> stream = context.create_stream().value();
    RememberingCooperation cooperation;
    int argument = 7;
    const KernelLaunch launch = launch_of(argument);
    const HeldCooperativeLaunch held = CooperativeLaunchCommand{cooperation, launch}.held();
    argument = 8;
    EXPECT_EQ(held.run(*stream), Status::Ok);
    EXPECT_EQ(cooperation.last_value, 7);
}
