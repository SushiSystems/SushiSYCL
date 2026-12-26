/**************************************************************************/
/* usable_hip_code.hpp                                                    */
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
 * @file usable_hip_code.hpp
 * @brief Declares which code of an image an AMD GPU runs.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <string_view>
#include <vector>

#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Returns the code objects of @p image that run on the architecture @p architecture,
    /// such as `gfx1036`: those compiled for it, then those of the generic architecture it is in.
    [[nodiscard]] std::vector<GpuBackend::CodeBytes>
    usable_hip_code(const DeviceImage::Image& image, std::string_view architecture);
} // namespace SushiSYCL::HipBackend
