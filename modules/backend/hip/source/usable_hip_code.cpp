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

#include <cstdint>
#include <string>

#include <SushiSYCL/target_amdgcn/amdgcn_architecture.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_generic_architectures.hpp>

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Appends the code objects of @p target to @p codes.
        void append_code_objects(const DeviceImage::ImageTarget& target,
                                 std::vector<GpuBackend::CodeBytes>& codes)
        {
            constexpr DeviceImage::PayloadKind K_CODE_OBJECT{'H', 'S', 'A', 'C'};
            for (const DeviceImage::Payload& payload : target.payloads)
            {
                if (payload.kind == K_CODE_OBJECT)
                {
                    codes.push_back(payload.bytes);
                }
            }
        }
    } // namespace

    std::vector<GpuBackend::CodeBytes> usable_hip_code(const DeviceImage::Image& image,
                                                       std::string_view architecture)
    {
        constexpr std::string_view K_PREFIX = "amd_gpu_";
        const std::uint64_t number =
            TargetAmdgcn::amdgcn_architecture(std::string(architecture).c_str());
        std::vector<GpuBackend::CodeBytes> native;
        std::vector<GpuBackend::CodeBytes> generic;
        for (const DeviceImage::ImageTarget& target : image.targets)
        {
            if (!target.name.starts_with(K_PREFIX))
            {
                continue;
            }
            const std::string_view compiled_for = target.name.substr(K_PREFIX.size());
            if (compiled_for == architecture)
            {
                append_code_objects(target, native);
            }
            else if (TargetAmdgcn::generic_architecture_serves(compiled_for.data(),
                                                               compiled_for.size(), number))
            {
                append_code_objects(target, generic);
            }
        }
        native.insert(native.end(), generic.begin(), generic.end());
        return native;
    }
} // namespace SushiSYCL::HipBackend
