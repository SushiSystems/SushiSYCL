/**************************************************************************/
/* test_external_semaphores.cpp                                           */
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
 * @file test_external_semaphores.cpp
 * @brief Tests semaphores of another interface in a GPU's streams.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <gtest/gtest.h>

#include <memory>
#include <string>
#include <vector>

#include <SushiSYCL/external_resources/external_semaphore.hpp>

#include "recording_driver.hpp"

using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Small_GpuExternalSemaphores, AreUsedInTheStreamOfTheCommand)
{
    DriverRecord record;
    const std::unique_ptr<Context> context = open_recorded(record);
    auto* const semaphores = context->capability<ExternalSemaphoreCapability>();
    ASSERT_NE(semaphores, nullptr);
    const std::unique_ptr<Stream> stream = context->create_stream().value();
    const ImportedSemaphore semaphore =
        semaphores->import_semaphore({ExternalSemaphoreKind::TimelineNtHandle, {}}).value();
    EXPECT_EQ(semaphores->wait(*stream, semaphore, 5), Status::Ok);
    EXPECT_EQ(semaphores->signal(*stream, semaphore, 6), Status::Ok);
    EXPECT_EQ(semaphores->release(semaphore), Status::Ok);
    EXPECT_EQ(record.calls,
              (std::vector<std::string>{"create_stream", "import_semaphore", "wait_semaphore 1 2 5",
                                        "signal_semaphore 1 2 6", "release_semaphore 2"}));
}

TEST(Small_GpuExternalSemaphores, AreNotOfferedWhenTheDriverHasNone)
{
    DriverRecord record;
    record.shares_with_others = false;
    EXPECT_EQ(open_recorded(record)->capability<ExternalSemaphoreCapability>(), nullptr);
}
