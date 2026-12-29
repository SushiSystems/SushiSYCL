/**************************************************************************/
/* hip_traits.cpp                                                         */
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
 * @file hip_traits.cpp
 * @brief Asks HIP what CUDA tells in another way.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_traits.hpp"

#include <memory>
#include <string_view>
#include <utility>

#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_architecture.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_kernel_object.hpp>

#include "hip_semaphore_kinds.hpp"
#include "hip_vendor.hpp"

namespace SushiSYCL::HipBackend
{
    std::string read_hip_architecture(const HipApi& api, int device)
    {
        const auto properties = std::make_unique<HipDeviceProperties>();
        if (api.get_device_properties(properties.get(), device) != 0)
        {
            return {};
        }
        // A feature such as xnack follows the name behind a colon.
        const std::string_view name(properties->architecture);
        return std::string(name.substr(0, name.find(':')));
    }

    GpuBackend::GpuTraits read_hip_traits(const HipApi& api, int device, std::string driver_version)
    {
        GpuBackend::GpuTraits traits =
            CudaInterface::read_traits<HipVendor>(api, device, std::move(driver_version));
        traits.vendor = "Advanced Micro Devices, Inc.";
        traits.vendor_id = 0x1002;
        traits.version = read_hip_architecture(api, device);
        traits.architecture = TargetAmdgcn::amdgcn_architecture(traits.version.c_str());
        traits.kernel_object_bytes = TargetAmdgcn::K_AMDGCN_KERNEL_OBJECT_BYTES;
        traits.timer_step_ns = 1000;
        traits.semaphore_kinds = hip_semaphore_kinds();
        // The attribute tells of moving pages; without them hipMallocManaged gives memory of the host.
        traits.has_shared_memory = true;
        return traits;
    }
} // namespace SushiSYCL::HipBackend
