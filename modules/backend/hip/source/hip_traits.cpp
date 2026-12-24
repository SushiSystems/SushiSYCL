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
 * @brief Asks HIP about a GPU.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_traits.hpp"

#include <array>
#include <cstdint>
#include <memory>
#include <string_view>
#include <utility>

#include <SushiSYCL/gpu_driver/platform_handles.hpp>
#include <SushiSYCL/target_amdgcn/amdgcn_architecture.hpp>

#include "hip_errors.hpp"
#include "hip_semaphore_kinds.hpp"

namespace SushiSYCL::HipBackend
{
    namespace
    {
        /// @brief Returns the UUID of @p device, or nothing when HIP refuses the question.
        std::optional<std::array<std::uint8_t, 16>> uuid_of(const HipApi& api, int device)
        {
            std::array<std::uint8_t, 16> uuid{};
            if (api.device_get_uuid(&uuid, device) != 0)
            {
                return std::nullopt;
            }
            return uuid;
        }

        /// @brief Returns the place of @p device on the PCI bus, or an empty text.
        std::string pci_address_of(const HipApi& api, int device)
        {
            std::array<char, 32> text{};
            const int error =
                api.device_get_pci_bus_id(text.data(), static_cast<int>(text.size() - 1), device);
            return error == 0 ? text.data() : "";
        }
    } // namespace

    std::optional<std::uint64_t> read_hip_free_memory(const HipApi& api, int device)
    {
        int previous = device;
        static_cast<void>(api.get_device(&previous));
        std::size_t free = 0;
        std::size_t total = 0;
        int error = api.set_device(device);
        if (error == 0)
        {
            error = api.mem_get_info(&free, &total);
            static_cast<void>(api.set_device(previous));
        }
        if (error != 0)
        {
            log_hip_error(api, "hipMemGetInfo", error);
            return std::nullopt;
        }
        return free;
    }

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

    std::uint64_t read_hip_attribute(const HipApi& api, HipAttribute attribute, int device)
    {
        int value = 0;
        const int error = api.device_get_attribute(&value, static_cast<int>(attribute), device);
        return error == 0 && value > 0 ? static_cast<std::uint64_t>(value) : 0;
    }

    GpuBackend::GpuTraits read_hip_traits(const HipApi& api, int device, std::string driver_version)
    {
        const auto ask = [&](HipAttribute attribute)
        {
            return read_hip_attribute(api, attribute, device);
        };
        std::array<char, 256> name{};
        std::size_t memory = 0;
        static_cast<void>(
            api.device_get_name(name.data(), static_cast<int>(name.size() - 1), device));
        static_cast<void>(api.device_total_mem(&memory, device));

        GpuBackend::GpuTraits traits;
        traits.name = name.data();
        traits.vendor = "Advanced Micro Devices, Inc.";
        traits.vendor_id = 0x1002;
        traits.version = read_hip_architecture(api, device);
        traits.architecture = TargetAmdgcn::amdgcn_architecture(traits.version.c_str());
        traits.driver_version = std::move(driver_version);
        traits.pci_address = pci_address_of(api, device);
        traits.uuid = uuid_of(api, device);
        traits.tells_free_memory = true;
        traits.compute_units = ask(HipAttribute::ComputeUnits);
        traits.memory_bytes = memory;
        traits.allocation_bytes = memory;
        traits.cache_bytes = ask(HipAttribute::CacheSize);
        traits.local_memory_bytes = ask(HipAttribute::LocalMemory);
        traits.group_items = ask(HipAttribute::GroupItems);
        traits.group_sizes = {ask(HipAttribute::GroupSizeZ), ask(HipAttribute::GroupSizeY),
                              ask(HipAttribute::GroupSizeX)};
        traits.timer_step_ns = 1000;
        traits.shares_host_memory = ask(HipAttribute::IsIntegrated) != 0;
        traits.has_shared_memory = ask(HipAttribute::HasManagedMemory) != 0;
        traits.has_concurrent_shared_memory = ask(HipAttribute::HasConcurrentAccess) != 0;
        traits.has_host_atomics = ask(HipAttribute::HasHostAtomics) != 0;
        traits.reaches_system_memory = ask(HipAttribute::ReachesSystemMemory) != 0;
        traits.memory_kinds = {GpuBackend::platform_memory_kind()};
        traits.semaphore_kinds = hip_semaphore_kinds();
        return traits;
    }
} // namespace SushiSYCL::HipBackend
