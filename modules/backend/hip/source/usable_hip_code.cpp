/**************************************************************************/
/* usable_hip_code.cpp                                                    */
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
 * @file usable_hip_code.cpp
 * @brief Finds the code objects of an image for an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include <SushiSYCL/hip/usable_hip_code.hpp>

namespace SushiSYCL::HipBackend
{
    std::vector<GpuBackend::CodeBytes> usable_hip_code(const DeviceImage::Image& image,
                                                       std::string_view architecture)
    {
        constexpr std::string_view K_PREFIX = "amd_gpu_";
        constexpr DeviceImage::PayloadKind K_CODE_OBJECT{'H', 'S', 'A', 'C'};
        std::vector<GpuBackend::CodeBytes> codes;
        for (const DeviceImage::ImageTarget& target : image.targets)
        {
            if (!target.name.starts_with(K_PREFIX) ||
                target.name.substr(K_PREFIX.size()) != architecture)
            {
                continue;
            }
            for (const DeviceImage::Payload& payload : target.payloads)
            {
                if (payload.kind == K_CODE_OBJECT)
                {
                    codes.push_back(payload.bytes);
                }
            }
        }
        return codes;
    }
} // namespace SushiSYCL::HipBackend
