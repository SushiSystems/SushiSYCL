/**************************************************************************/
/* usable_spirv.hpp                                                       */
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
 * @file usable_spirv.hpp
 * @brief Declares which code of an image an Intel GPU runs.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Returns the SPIR-V modules of @p image, which the driver compiles for its GPU.
    [[nodiscard]] std::vector<GpuBackend::CodeBytes> usable_spirv(const DeviceImage::Image& image);
} // namespace SushiSYCL::LevelZeroBackend
