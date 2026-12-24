/**************************************************************************/
/* test_handles_linux.cpp                                                 */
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
 * @file test_handles_linux.cpp
 * @brief Tests which handles Vulkan gives out on Linux.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include <gtest/gtest.h>

#if defined(__linux__)

using namespace SushiSYCL::GpuBackend;
using SushiSYCL::Runtime::ExternalMemoryKind;
using SushiSYCL::Runtime::ExternalSemaphoreKind;

TEST(Small_PlatformHandles, AreThoseOfLinux)
{
    EXPECT_EQ(platform_memory_kind(), ExternalMemoryKind::FileDescriptor);
    EXPECT_EQ(platform_binary_kind(), ExternalSemaphoreKind::FileDescriptor);
    EXPECT_EQ(platform_timeline_kind(), ExternalSemaphoreKind::TimelineFileDescriptor);
}

#endif
