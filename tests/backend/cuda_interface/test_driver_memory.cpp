/**************************************************************************/
/* test_driver_memory.cpp                                                 */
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
 * @file test_driver_memory.cpp
 * @brief Tests which call allocates and frees each kind of memory.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_memory.hpp>

#include <gtest/gtest.h>

#include <SushiLog/log/log_capture.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::Runtime::MemoryKind;

TEST_F(Small_CudaInterface, MemoryIsFreedWithTheCallThatBelongsToItsKind)
{
    for (const MemoryKind kind : {MemoryKind::Device, MemoryKind::Shared, MemoryKind::Host})
    {
        EXPECT_EQ(driver_.memory->release(kind, driver_.memory->allocate(kind, 64).value()),
                  Status::Ok);
    }

    EXPECT_EQ(fake_record().calls_of("mem_alloc"), 1U);
    EXPECT_EQ(fake_record().calls_of("mem_alloc_managed"), 1U);
    EXPECT_EQ(fake_record().calls_of("mem_free"), 2U);
    EXPECT_EQ(fake_record().calls_of("mem_host_alloc"), 1U);
    EXPECT_EQ(fake_record().calls_of("mem_free_host"), 1U);
}

TEST_F(Small_CudaInterface, MemorySaysWhichKindRanOut)
{
    fake_record().failures = {{"mem_alloc", 2}, {"mem_host_alloc", 2}};
    const SushiLog::LogCapture capture;

    EXPECT_EQ(driver_.memory->allocate(MemoryKind::Device, 64).status(),
              Status::OutOfDeviceMemory);
    EXPECT_EQ(driver_.memory->allocate(MemoryKind::Host, 64).status(), Status::OutOfHostMemory);
}
