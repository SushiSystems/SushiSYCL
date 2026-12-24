/**************************************************************************/
/* test_driver_external_semaphores.cpp                                    */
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
 * @file test_driver_external_semaphores.cpp
 * @brief Tests semaphores of another interface in a stream.
 * @author Mustafa Garip
 * @see tests/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_external_semaphores.hpp>

#include <gtest/gtest.h>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>

#include "fake_vendor.hpp"

using SushiSYCL::Status;
using SushiSYCL::GpuBackend::ExternalSemaphoreCalls;
using SushiSYCL::GpuBackend::platform_timeline_kind;

TEST_F(Small_CudaInterface, ImportedSemaphoreWaitsForAValueAndSignalsTheNext)
{
    ExternalSemaphoreCalls& semaphores = *driver_.external_semaphores;
    const auto semaphore = semaphores.import_semaphore({platform_timeline_kind(), {}});
    ASSERT_TRUE(semaphore);

    EXPECT_EQ(semaphores.wait(stream_, semaphore.value(), 7), Status::Ok);
    EXPECT_EQ(fake_record().use.value, 7U);
    EXPECT_EQ(semaphores.signal(stream_, semaphore.value(), 8), Status::Ok);
    EXPECT_EQ(fake_record().use.value, 8U);
    EXPECT_EQ(semaphores.release(semaphore.value()), Status::Ok);
    EXPECT_EQ(fake_record().calls_of("wait_external_semaphores"), 1U);
    EXPECT_EQ(fake_record().calls_of("signal_external_semaphores"), 1U);
    EXPECT_EQ(fake_record().calls_of("destroy_external_semaphore"), 1U);
}
