/**************************************************************************/
/* test_semaphores_windows.cpp                                            */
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
 * @file test_semaphores_windows.cpp
 * @brief Tests which semaphores an AMD GPU lists on Windows.
 * @author Mustafa Garip
 * @see tests/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_backend.hpp>

#include <gtest/gtest.h>

#include <cstdint>
#include <vector>

#include <SushiSYCL/backend_interface/device.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>

#include "fake_hip.hpp"

#if defined(_WIN32)

using SushiSYCL::HipBackend::HipBackend;
using SushiSYCL::HipBackend::LoadedHipApi;
using SushiSYCL::Runtime::ExternalSemaphoreKind;
using SushiSYCL::Runtime::K_EXTERNAL_SEMAPHORE_KINDS;

TEST(Small_HipSemaphores, ImportsBinarySemaphoresOnWindows)
{
    HipBackend backend(
        []
        {
            return LoadedHipApi{fake_hip(), {}};
        });
    const auto platforms = backend.find_platforms();
    const auto kinds =
        SushiSYCL::Runtime::ask(*platforms.at(0).devices.at(0), K_EXTERNAL_SEMAPHORE_KINDS);
    EXPECT_EQ(kinds.value(), (std::vector<std::uint64_t>{static_cast<std::uint64_t>(
                                ExternalSemaphoreKind::NtHandle)}));
}

#endif
