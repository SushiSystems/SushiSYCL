/**************************************************************************/
/* compile_device_needs.cpp                                               */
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
 * @file compile_device_needs.cpp
 * @brief Checks when a kernel runs on every device.
 * @author Mustafa Garip
 * @see tests/direct/commands/README.md
 */

#include <SushiSYCL/commands/device_needs.hpp>

using SushiSYCL::DeviceNeeds;
using SushiSYCL::ProgressNeeds;

namespace DeviceNeedsChecks
{
    inline constexpr const char* K_FLAGS[] = {"aspect::fp64"};
} // namespace DeviceNeedsChecks

static_assert(DeviceNeeds{}.is_empty());
static_assert(!DeviceNeeds{16, nullptr, 0}.is_empty());
static_assert(!DeviceNeeds{0, DeviceNeedsChecks::K_FLAGS, 1}.is_empty());
static_assert(ProgressNeeds{}.is_empty() && !ProgressNeeds{0, 0, 1}.is_empty());
static_assert(!DeviceNeeds{0, nullptr, 0, {1, 0, 0}}.is_empty());
