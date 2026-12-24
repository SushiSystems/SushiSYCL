/**************************************************************************/
/* test_semaphore_commands.cpp                                            */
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
 * @file test_semaphore_commands.cpp
 * @brief Tests the commands of a queue that use a semaphore of another interface.
 * @author Mustafa Garip
 * @see tests/runtime/external_resources/README.md
 */

#include <SushiSYCL/external_resources/semaphore_commands.hpp>

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/recording_backend/recording_context.hpp>

#include "written_semaphores.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

namespace
{
    constexpr ImportedSemaphore K_SEMAPHORE{7};
} // namespace

TEST(Small_SemaphoreCommands, GiveTheStreamTheSemaphoreAndItsValue)
{
    SushiSYCL::RecordingBackend::RecordingContext context;
    const std::unique_ptr<Stream> stream = context.create_stream().value();
    WrittenSemaphores semaphores;
    EXPECT_EQ((SemaphoreWaitCommand{semaphores, K_SEMAPHORE, 3}.run(*stream)), Status::Ok);
    EXPECT_EQ((SemaphoreSignalCommand{semaphores, K_SEMAPHORE, 4}.held().run(*stream)), Status::Ok);
    EXPECT_EQ(semaphores.uses, (std::vector<std::string>{"wait 7 3", "signal 7 4"}));
    EXPECT_EQ(semaphores.stream, stream.get());
}

TEST(Small_SemaphoreCommands, AreGivenAfterAFailureToo)
{
    EXPECT_TRUE(SemaphoreWaitCommand::K_RUNS_AFTER_FAILURE);
    EXPECT_TRUE(SemaphoreSignalCommand::K_RUNS_AFTER_FAILURE);
}
