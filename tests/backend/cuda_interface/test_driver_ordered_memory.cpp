/**************************************************************************/
/* test_driver_ordered_memory.cpp                                         */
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
 * @file test_driver_ordered_memory.cpp
 * @brief Tests memory that is allocated by a command of a stream.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_ordered_memory.hpp>

#include <gtest/gtest.h>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::CudaInterface::DriverOrderedMemory;

TEST_F(Small_CudaInterface, OrderedMemoryComesAndGoesInAStream)
{
    DriverOrderedMemory<FakeVendor> memory(device_);
    void* const block = memory.allocate(stream_, 64).value();

    EXPECT_EQ(memory.release(stream_, block), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("mem_alloc_async"), 1U);
    EXPECT_EQ(fake_record().calls_of("mem_free_async"), 1U);
}
