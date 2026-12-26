/**************************************************************************/
/* cuda_modules.hpp                                                       */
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
 * @file cuda_modules.hpp
 * @brief Declares CudaModules, the modules of an NVIDIA GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <optional>
#include <string_view>
#include <vector>

#include <SushiSYCL/cuda_interface/driver_modules.hpp>

#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Adds what CUDA loads, the local memory of a kernel and the size of its object to the
    /// calls it shares with HIP.
    class CudaModules final : public CudaInterface::DriverModules<CudaVendor>
    {
        public:
            /// @brief Calls the driver through @p device and asks for its compute capability.
            explicit CudaModules(std::shared_ptr<const CudaDevice> device);

            [[nodiscard]] std::vector<GpuBackend::CodeBytes>
            usable_code(const DeviceImage::Image& image) const override;

            [[nodiscard]] Result<GpuBackend::ModuleHandle>
            load_module(GpuBackend::CodeBytes code) override;

            /// @brief Finds the kernel and lets its groups have all local memory the device tells.
            [[nodiscard]] Result<GpuBackend::FunctionHandle>
            find_function(GpuBackend::ModuleHandle module, std::string_view name) override;

            [[nodiscard]] std::optional<std::size_t>
            argument_size(GpuBackend::FunctionHandle function) override;

        private:
            /// @brief Lets a launch of @p function have the local memory its variables leave.
            [[nodiscard]] Status allow_local_memory(GpuBackend::FunctionHandle function);

            int capability_;
            std::uint64_t local_memory_;
    };
} // namespace SushiSYCL::CudaBackend
