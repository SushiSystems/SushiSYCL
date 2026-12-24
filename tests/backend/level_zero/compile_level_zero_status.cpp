/**************************************************************************/
/* compile_level_zero_status.cpp                                          */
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
 * @file compile_level_zero_status.cpp
 * @brief Checks at compile time what the results of Level Zero mean.
 * @author Mustafa Garip
 * @see tests/backend/level_zero/README.md
 */

#include <SushiSYCL/level_zero/level_zero_status.hpp>

using SushiSYCL::Status;
using SushiSYCL::LevelZeroBackend::level_zero_status;

static_assert(level_zero_status(0) == Status::Ok);
static_assert(level_zero_status(0x70000001) == Status::DeviceLost, "ERROR_DEVICE_LOST");
static_assert(level_zero_status(0x70000003) == Status::OutOfDeviceMemory,
              "ERROR_OUT_OF_DEVICE_MEMORY");
static_assert(level_zero_status(0x70000004) == Status::Unsupported, "ERROR_MODULE_BUILD_FAILURE");
static_assert(level_zero_status(0x7ffffffe) == Status::BackendFailure, "ERROR_UNKNOWN");
