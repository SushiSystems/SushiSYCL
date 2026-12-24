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
 * @brief Asks the CUDA driver about a GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_traits.hpp"

#include <array>
#include <cstdint>
#include <utility>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>
#include <SushiSYCL/target_contract/architecture_number.hpp>

#include "cuda_errors.hpp"

namespace SushiSYCL::CudaBackend
{
    namespace
    {
        /// @brief Is the first compute capability whose GPUs multiply fragments of 16-bit numbers.
        constexpr std::uint64_t K_FIRST_MATRIX_ARCHITECTURE = 7;

        /// @brief Is the edge of those fragments, the `K_FRAGMENT_EDGE` of the NVIDIA target.
        constexpr std::uint64_t K_MATRIX_FRAGMENT_EDGE = 16;

        /// @brief Returns the UUID of @p device, or nothing when the driver refuses the question.
        std::optional<std::array<std::uint8_t, 16>> uuid_of(const CudaApi& api, int device)
        {
            std::array<std::uint8_t, 16> uuid{};
            if (api.device_get_uuid(&uuid, device) != 0)
            {
                return std::nullopt;
            }
            return uuid;
        }

        /// @brief Returns the place of @p device on the PCI bus, or an empty text.
        std::string pci_address_of(const CudaApi& api, int device)
        {
            std::array<char, 32> text{};
            const int error =
                api.device_get_pci_bus_id(text.data(), static_cast<int>(text.size() - 1), device);
            return error == 0 ? text.data() : "";
        }
    } // namespace

    std::optional<std::uint64_t> read_cuda_free_memory(const CudaApi& api, int device)
    {
        void* context = nullptr;
        if (const int error = api.primary_context_retain(&context, device); error != 0)
        {
            log_cuda_error(api, "cuDevicePrimaryCtxRetain", error);
            return std::nullopt;
        }
        void* previous = nullptr;
        static_cast<void>(api.context_get_current(&previous));
        std::size_t free = 0;
        std::size_t total = 0;
        int error = api.context_set_current(context);
        if (error == 0)
        {
            error = api.mem_get_info(&free, &total);
            static_cast<void>(api.context_set_current(previous));
        }
        static_cast<void>(api.primary_context_release(device));
        if (error != 0)
        {
            log_cuda_error(api, "cuMemGetInfo", error);
            return std::nullopt;
        }
        return free;
    }

    GpuBackend::GpuTraits read_cuda_traits(const CudaApi& api, int device,
                                           std::string driver_version)
    {
        const auto ask = [&](CudaAttribute attribute)
        {
            int value = 0;
            const int error = api.device_get_attribute(&value, static_cast<int>(attribute), device);
            return error == 0 && value > 0 ? static_cast<std::uint64_t>(value) : 0;
        };
        std::array<char, 256> name{};
        std::size_t memory = 0;
        static_cast<void>(
            api.device_get_name(name.data(), static_cast<int>(name.size() - 1), device));
        static_cast<void>(api.device_total_mem(&memory, device));

        GpuBackend::GpuTraits traits;
        traits.name = name.data();
        traits.vendor = "NVIDIA Corporation";
        traits.vendor_id = 0x10de;
        const std::uint64_t architecture = ask(CudaAttribute::ArchitectureMajor);
        const std::uint64_t revision = ask(CudaAttribute::ArchitectureMinor);
        traits.version = std::to_string(architecture) + "." + std::to_string(revision);
        traits.architecture =
            architecture_number(ArchitectureFamily::Nvidia, architecture, revision);
        traits.driver_version = std::move(driver_version);
        traits.pci_address = pci_address_of(api, device);
        traits.uuid = uuid_of(api, device);
        traits.tells_free_memory = true;
        traits.compute_units = ask(CudaAttribute::ComputeUnits);
        traits.memory_bytes = memory;
        traits.allocation_bytes = memory;
        traits.cache_bytes = ask(CudaAttribute::CacheSize);
        traits.local_memory_bytes = ask(CudaAttribute::LocalMemory);
        traits.group_items = ask(CudaAttribute::GroupItems);
        traits.group_sizes = {ask(CudaAttribute::GroupSizeZ), ask(CudaAttribute::GroupSizeY),
                              ask(CudaAttribute::GroupSizeX)};
        traits.half_product_edge =
            architecture >= K_FIRST_MATRIX_ARCHITECTURE ? K_MATRIX_FRAGMENT_EDGE : 0;
        traits.timer_step_ns = 500;
        traits.shares_host_memory = ask(CudaAttribute::IsIntegrated) != 0;
        traits.has_shared_memory = ask(CudaAttribute::HasManagedMemory) != 0;
        traits.has_concurrent_shared_memory = ask(CudaAttribute::HasConcurrentAccess) != 0;
        traits.has_host_atomics = ask(CudaAttribute::HasHostAtomics) != 0;
        traits.reaches_system_memory = ask(CudaAttribute::ReachesSystemMemory) != 0;
        traits.memory_kinds = {GpuBackend::platform_memory_kind()};
        traits.semaphore_kinds = {GpuBackend::platform_binary_kind()};
        if (ask(CudaAttribute::CountsForVulkan) != 0)
        {
            traits.semaphore_kinds.push_back(GpuBackend::platform_timeline_kind());
        }
        return traits;
    }
} // namespace SushiSYCL::CudaBackend
