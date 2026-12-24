/**************************************************************************/
/* hip_modules.hpp                                                        */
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
 * @file hip_modules.hpp
 * @brief Declares HipModules, the modules of an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <cstddef>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <SushiSYCL/cuda_interface/driver_modules.hpp>

#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    /// @brief Adds what HIP loads to the calls it shares with CUDA.
    class HipModules final : public CudaInterface::DriverModules<HipVendor>
    {
        public:
            /// @brief Calls HIP through @p device and asks for its architecture.
            explicit HipModules(std::shared_ptr<const HipDevice> device);

            [[nodiscard]] std::vector<GpuBackend::CodeBytes>
            usable_code(const DeviceImage::Image& image) const override;

            [[nodiscard]] Result<GpuBackend::ModuleHandle>
            load_module(GpuBackend::CodeBytes code) override;

            /// @brief Returns nothing, since HIP does not tell.
            [[nodiscard]] std::optional<std::size_t>
            argument_size(GpuBackend::FunctionHandle function) override;

        private:
            std::string architecture_;
    };
} // namespace SushiSYCL::HipBackend
