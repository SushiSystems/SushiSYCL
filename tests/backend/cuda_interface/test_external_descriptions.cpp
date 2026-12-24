/**************************************************************************/
/* test_external_descriptions.cpp                                         */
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
 * @file test_external_descriptions.cpp
 * @brief Tests how a shared object is described to CUDA and HIP.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/external_descriptions.hpp>

#include <gtest/gtest.h>

using namespace SushiSYCL::CudaInterface;
using namespace SushiSYCL::Runtime;
using SushiSYCL::Status;

TEST(Small_ExternalDescriptions, NameAFileOfVulkanWithItsSize)
{
    const auto described =
        describe_memory({ExternalMemoryKind::FileDescriptor, {nullptr, nullptr, 9}, 4096});
    ASSERT_TRUE(described);
    EXPECT_EQ(described.value().kind, 1);
    EXPECT_EQ(described.value().object.file_descriptor, 9);
    EXPECT_EQ(described.value().size, 4096U);
}

TEST(Small_ExternalDescriptions, NameAnNtObjectByHandleOrName)
{
    int object = 0;
    const auto described =
        describe_memory({ExternalMemoryKind::NtHandle, {&object, L"name", -1}, 4096});
    ASSERT_TRUE(described);
    EXPECT_EQ(described.value().kind, 2);
    EXPECT_EQ(described.value().object.nt.handle, &object);
    EXPECT_NE(described.value().object.nt.name, nullptr);
}

TEST(Small_ExternalDescriptions, TellATimelineFromABinarySemaphore)
{
    const auto kind_of = [](ExternalSemaphoreKind kind)
    {
        return describe_semaphore({kind, {}}).value().kind;
    };
    EXPECT_EQ(kind_of(ExternalSemaphoreKind::FileDescriptor), 1);
    EXPECT_EQ(kind_of(ExternalSemaphoreKind::NtHandle), 2);
    EXPECT_EQ(kind_of(ExternalSemaphoreKind::TimelineFileDescriptor), 9);
    EXPECT_EQ(kind_of(ExternalSemaphoreKind::TimelineNtHandle), 10);
}

TEST(Small_ExternalDescriptions, TakeTheFileOfATimeline)
{
    const auto described =
        describe_semaphore({ExternalSemaphoreKind::TimelineFileDescriptor, {nullptr, nullptr, 5}});
    ASSERT_TRUE(described);
    EXPECT_EQ(described.value().object.file_descriptor, 5);
}

TEST(Small_ExternalDescriptions, RefuseWhatIsNotVulkans)
{
    EXPECT_EQ(describe_memory({ExternalMemoryKind::D3d12Resource, {}, 1}).status(),
              Status::Unsupported);
    EXPECT_EQ(describe_semaphore({ExternalSemaphoreKind::D3d12Fence, {}}).status(),
              Status::Unsupported);
}
