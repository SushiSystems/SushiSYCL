/**************************************************************************/
/* test_driver_external_memory.cpp                                        */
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
 * @file test_driver_external_memory.cpp
 * @brief Tests the import of memory of another interface.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_external_memory.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::GpuBackend::platform_memory_kind;

TEST_F(Small_CudaInterface, ImportedMemoryIsMappedInPartsAndFreed)
{
    SushiSYCL::Runtime::ExternalMemoryCapability& imports = *driver_.external_memory;
    const auto memory = imports.import_memory({platform_memory_kind(), {}, 1024});
    ASSERT_TRUE(memory);
    EXPECT_EQ(fake_record().memory.size, 1024U);

    void* const address = imports.map(memory.value(), {16, 32}).value();
    EXPECT_EQ(address, fake_record().shared.data() + 16);
    EXPECT_EQ(imports.unmap(address), Status::Ok);
    EXPECT_EQ(imports.release(memory.value()), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("mem_free"), 1U);
    EXPECT_EQ(fake_record().calls_of("destroy_external_memory"), 1U);
}
