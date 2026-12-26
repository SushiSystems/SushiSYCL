/**************************************************************************/
/* cuda_traits.cpp                                                        */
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
 * @file cuda_traits.cpp
 * @brief Asks the CUDA driver what HIP tells in another way.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_traits.hpp"

#include <cstdint>
#include <utility>

#include <SushiSYCL/cuda_interface/device_traits.hpp>
#include <SushiSYCL/gpu_driver/platform_handles.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_nvptx/nvptx_kernel_object.hpp>

#include "cuda_vendor.hpp"

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        /// @brief Is the first compute capability whose GPUs multiply fragments of 16-bit numbers.
        constexpr std::uint64_t K_FIRST_MATRIX_ARCHITECTURE = 7;

        /// @brief Is the edge of those fragments, the `K_FRAGMENT_EDGE` of the NVIDIA target.
        constexpr std::uint64_t K_MATRIX_FRAGMENT_EDGE = 16;
    } // namespace

    std::uint64_t local_memory_of(const CudaApi& api, int device)
    {
        const std::uint64_t most =
            CudaInterface::read_attribute<CudaVendor>(api, CudaAttribute::LocalMemory, device);
        const std::uint64_t taken = CudaInterface::read_attribute<CudaVendor>(
            api, CudaAttribute::DriverLocalMemory, device);
        return most > taken ? most - taken : 0;
    }

    GpuBackend::GpuTraits read_cuda_traits(const CudaApi& api, int device,
                                           std::string driver_version)
    {
        const auto ask = [&](CudaAttribute attribute)
        {
            return CudaInterface::read_attribute<CudaVendor>(api, attribute, device);
        };
        const std::uint64_t architecture = ask(CudaAttribute::ArchitectureMajor);
        const std::uint64_t revision = ask(CudaAttribute::ArchitectureMinor);

        GpuBackend::GpuTraits traits =
            CudaInterface::read_traits<CudaVendor>(api, device, std::move(driver_version));
        traits.vendor = "NVIDIA Corporation";
        traits.vendor_id = 0x10de;
        traits.version = std::to_string(architecture) + "." + std::to_string(revision);
        traits.architecture =
            architecture_number(ArchitectureFamily::Nvidia, architecture, revision);
        traits.half_product_edge =
            architecture >= K_FIRST_MATRIX_ARCHITECTURE ? K_MATRIX_FRAGMENT_EDGE : 0;
        traits.kernel_object_bytes = TargetNvptx::K_NVPTX_KERNEL_OBJECT_BYTES;
        traits.local_memory_bytes = local_memory_of(api, device);
        traits.timer_step_ns = 500;
        traits.semaphore_kinds = {GpuBackend::platform_binary_kind()};
        if (ask(CudaAttribute::CountsForVulkan) != 0)
        {
            traits.semaphore_kinds.push_back(GpuBackend::platform_timeline_kind());
        }
        return traits;
    }
} // namespace SushiSYCL::CudaBackend
