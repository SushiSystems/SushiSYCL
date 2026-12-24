/**************************************************************************/
/* cuda_backend.cpp                                                       */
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
 * @file cuda_backend.cpp
 * @brief Lists the NVIDIA GPUs of the machine.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include <SushiSYCL/cuda/cuda_backend.hpp>

#include <string>
#include <utility>

#include <SushiSYCL/cuda/cuda_driver.hpp>
#include <SushiSYCL/cuda_interface/device_listing.hpp>

#include "cuda_traits.hpp"
#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        /// @brief Returns the version of the driver, such as `CUDA 12.6`.
        std::string driver_version_of(const CudaApi& api)
        {
            int version = 0;
            static_cast<void>(api.get_version(&version));
            return "CUDA " + std::to_string(version / 1000) + "." +
                   std::to_string(version % 1000 / 10);
        }
    } // namespace

    CudaBackend::CudaBackend(CudaApiLoader load) : load_(std::move(load))
    {
    }

    std::string_view CudaBackend::name() const noexcept
    {
        return "cuda";
    }

    std::uint32_t CudaBackend::number() const noexcept
    {
        return K_NUMBER;
    }

    std::vector<Runtime::Platform> CudaBackend::find_platforms()
    {
        const LoadedCudaApi loaded = load_();
        const int count = CudaInterface::count_devices<CudaVendor>(loaded);
        if (count == 0)
        {
            return {};
        }
        const CudaApi& api = *loaded.table;
        Runtime::Platform platform;
        platform.name = "NVIDIA CUDA";
        platform.vendor = "NVIDIA Corporation";
        platform.version = driver_version_of(api);
        for (int ordinal = 0; ordinal < count; ++ordinal)
        {
            int device = 0;
            if (CudaInterface::checked<CudaVendor>(api, api.device_get.name(),
                                                   api.device_get(&device, ordinal)) != Status::Ok)
            {
                continue;
            }
            platform.devices.push_back(CudaInterface::list_device<CudaVendor>(
                loaded.table, device, read_cuda_traits(api, device, platform.version),
                open_cuda_driver));
        }
        std::vector<Runtime::Platform> platforms;
        platforms.push_back(std::move(platform));
        return platforms;
    }
} // namespace SushiSYCL::CudaBackend
