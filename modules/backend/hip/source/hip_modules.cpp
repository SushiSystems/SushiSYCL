/**************************************************************************/
/* hip_modules.cpp                                                        */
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
 * @file hip_modules.cpp
 * @brief Loads code objects on an AMD GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_modules.hpp"

#include <SushiSYCL/hip/usable_hip_code.hpp>

#include "hip_traits.hpp"

namespace SushiSYCL::HipBackend
{
    HipModules::HipModules(std::shared_ptr<const HipDevice> device)
        : DriverModules(device),
          architecture_(read_hip_architecture(device->api(), device->number()))
    {
    }

    std::vector<GpuBackend::CodeBytes>
    HipModules::usable_code(const DeviceImage::Image& image) const
    {
        return usable_hip_code(image, architecture_);
    }

    Result<GpuBackend::ModuleHandle> HipModules::load_module(GpuBackend::CodeBytes code)
    {
        void* module = nullptr;
        const Status status = device().call(device().api().module_load_data, &module, code.data());
        if (status != Status::Ok)
        {
            return status;
        }
        return GpuBackend::handle_of<GpuBackend::ModuleHandle>(module);
    }

    std::optional<std::size_t> HipModules::argument_size(GpuBackend::FunctionHandle /*function*/)
    {
        return std::nullopt;
    }
} // namespace SushiSYCL::HipBackend
