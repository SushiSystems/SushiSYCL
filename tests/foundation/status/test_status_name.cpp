/**************************************************************************/
/* test_status_name.cpp                                                   */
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
 * @file test_status_name.cpp
 * @brief Tests the names of the statuses.
 * @author Mustafa Garip
 * @see tests/foundation/status/README.md
 */

#include <SushiSYCL/status/status_name.hpp>

#include <gtest/gtest.h>

#include <array>
#include <set>
#include <string_view>

using SushiSYCL::Status;

namespace
{
    /// @brief Lists every status.
    constexpr std::array K_NAMED_STATUSES{Status::Ok,
                                          Status::NoDevice,
                                          Status::OutOfDeviceMemory,
                                          Status::OutOfHostMemory,
                                          Status::HostTaskFailed,
                                          Status::SelfWait,
                                          Status::TopologyMismatch,
                                          Status::GraphMisuse,
                                          Status::ForeignObject,
                                          Status::Unsupported,
                                          Status::InvalidGroupSize,
                                          Status::WeakerProgress,
                                          Status::BackendFailure,
                                          Status::KernelFault,
                                          Status::DeviceLost};
} // namespace

TEST(Small_StatusName, NamesEveryStatusDifferently)
{
    std::set<std::string_view> names;
    for (const Status status : K_NAMED_STATUSES)
    {
        names.insert(SushiSYCL::status_name(status));
    }
    EXPECT_EQ(names.size(), K_NAMED_STATUSES.size());
    EXPECT_FALSE(names.contains("Unknown"));
}
