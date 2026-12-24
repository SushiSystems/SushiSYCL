/**************************************************************************/
/* usable_cuda_code.hpp                                                   */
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
 * @file usable_cuda_code.hpp
 * @brief Declares which code of an image an NVIDIA GPU runs.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <vector>

#include <SushiSYCL/device_image/image.hpp>
#include <SushiSYCL/gpu_driver/module_calls.hpp>

namespace SushiSYCL::CudaBackend
{
    /**
     * @brief Returns the code of @p image for a GPU of a compute capability, the best first.
     *
     * A cubin runs on its own major version from its minor version on. PTX runs on every later GPU,
     * after the driver compiled it, so it comes last.
     * @param capability Ten times the major version plus the minor one, such as 86.
     */
    [[nodiscard]] std::vector<GpuBackend::CodeBytes>
    usable_cuda_code(const DeviceImage::Image& image, int capability);
} // namespace SushiSYCL::CudaBackend
