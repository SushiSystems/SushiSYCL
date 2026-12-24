/**************************************************************************/
/* level_zero_traits.hpp                                                  */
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
 * @file level_zero_traits.hpp
 * @brief Declares what Level Zero tells about a GPU.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <string>

#include <SushiSYCL/gpu_driver/gpu_traits.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Reads the traits of @p device, which @p properties describe, driven by
    /// @p driver_version.
    [[nodiscard]] GpuBackend::GpuTraits read_level_zero_traits(const LevelZeroApi& api,
                                                               void* device,
                                                               const DeviceProperties& properties,
                                                               std::string driver_version);
} // namespace SushiSYCL::LevelZeroBackend
