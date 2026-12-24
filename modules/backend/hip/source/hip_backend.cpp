/**************************************************************************/
/* hip_backend.cpp                                                        */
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
 * @file hip_backend.cpp
 * @brief Lists the AMD GPUs of the machine.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include <SushiSYCL/hip/hip_backend.hpp>

#include <cstdint>
#include <string>
#include <utility>

#include <SushiSYCL/cuda_interface/device_listing.hpp>
#include <SushiSYCL/hip/hip_driver.hpp>
#include <SushiSYCL/logging/log.hpp>

#include "hip_log_category.hpp"
#include "hip_traits.hpp"
#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Is the size of the sub-groups the kernels for AMD are compiled for.
        constexpr std::uint64_t K_SUB_GROUP_SIZE = 32;

        /// @brief Returns the version of HIP, such as `HIP 6.2`.
        std::string driver_version_of(const HipApi& api)
        {
            int version = 0;
            static_cast<void>(api.get_version(&version));
            return "HIP " + std::to_string(version / 10'000'000) + "." +
                   std::to_string(version / 100'000 % 100);
        }
    } // namespace

    HipBackend::HipBackend(HipApiLoader load) : load_(std::move(load))
    {
    }

    std::string_view HipBackend::name() const noexcept
    {
        return "hip";
    }

    std::uint32_t HipBackend::number() const noexcept
    {
        return K_NUMBER;
    }

    std::vector<Runtime::Platform> HipBackend::find_platforms()
    {
        const LoadedHipApi loaded = load_();
        const int count = CudaInterface::count_devices<HipVendor>(loaded);
        if (count == 0)
        {
            return {};
        }
        const HipApi& api = *loaded.table;
        Runtime::Platform platform;
        platform.name = "AMD HIP";
        platform.vendor = "Advanced Micro Devices, Inc.";
        platform.version = driver_version_of(api);
        for (int device = 0; device < count; ++device)
        {
            const GpuBackend::GpuTraits traits = read_hip_traits(api, device, platform.version);
            const std::uint64_t width =
                CudaInterface::read_attribute<HipVendor>(api, HipAttribute::SubGroupSize, device);
            if (width != K_SUB_GROUP_SIZE)
            {
                SY_LOG_INFO(K_HIP_LOG_CATEGORY,
                            "{} ({}) runs waves of {} work-items and the kernels need waves of {}; "
                            "it is not listed",
                            traits.name, traits.version, width, K_SUB_GROUP_SIZE);
                continue;
            }
            platform.devices.push_back(CudaInterface::list_device<HipVendor>(
                loaded.table, device, traits, open_hip_driver));
        }
        std::vector<Runtime::Platform> platforms;
        if (!platform.devices.empty())
        {
            platforms.push_back(std::move(platform));
        }
        return platforms;
    }
} // namespace SushiSYCL::HipBackend
