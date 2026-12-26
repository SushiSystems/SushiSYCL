/**************************************************************************/
/* device_traits.hpp                                                      */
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
 * @file device_traits.hpp
 * @brief Reads what the drivers of CUDA and HIP tell about a device alike.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <utility>

#include <SushiSYCL/cuda_interface/driver_errors.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/gpu_driver/gpu_traits.hpp>
#include <SushiSYCL/gpu_driver/platform_handles.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Returns a property of the device @p device, or 0 when the driver refuses the
    /// question.
    template <Vendor Type>
    [[nodiscard]] std::uint64_t
    read_attribute(const typename Type::Api& api, typename Type::Attribute attribute, int device)
    {
        int value = 0;
        const int error = api.device_get_attribute(&value, static_cast<int>(attribute), device);
        return error == 0 && value > 0 ? static_cast<std::uint64_t>(value) : 0;
    }

    /// @brief Returns the UUID of the device @p device, or nothing when the driver refuses the
    /// question.
    template <Vendor Type>
    [[nodiscard]] std::optional<std::array<std::uint8_t, 16>>
    read_uuid(const typename Type::Api& api, int device)
    {
        std::array<std::uint8_t, 16> uuid{};
        return api.device_get_uuid(&uuid, device) == 0 ? std::optional(uuid) : std::nullopt;
    }

    /// @brief Returns the place of the device @p device on the PCI bus, or an empty text.
    template <Vendor Type>
    [[nodiscard]] std::string read_pci_address(const typename Type::Api& api, int device)
    {
        std::array<char, 32> text{};
        const int error =
            api.device_get_pci_bus_id(text.data(), static_cast<int>(text.size() - 1), device);
        return error == 0 ? text.data() : "";
    }

    /// @brief Returns how many bytes of the device @p device are free now, or nothing when the
    /// driver refuses the question; the thread's own context is current again afterwards.
    template <Vendor Type>
    [[nodiscard]] std::optional<std::uint64_t> read_free_memory(const typename Type::Api& api,
                                                                int device)
    {
        using Context = typename Type::Context;
        const auto previous = Context::current(api);
        std::size_t free = 0;
        std::size_t total = 0;
        Status status = Status::Ok;
        {
            Context context(api, device);
            status = context.open();
            status = status == Status::Ok ? context.enter() : status;
            if (status == Status::Ok)
            {
                status = checked<Type>(api, api.mem_get_info.name(),
                                       api.mem_get_info(&free, &total));
                Context::restore(api, previous);
            }
        }
        return status == Status::Ok ? std::optional<std::uint64_t>(free) : std::nullopt;
    }

    /// @brief Turns the kilohertz of both drivers into the megahertz of SYCL.
    inline constexpr std::uint64_t K_KILOHERTZ_PER_MEGAHERTZ = 1000;

    /// @brief Reads the traits both vendors' drivers tell about the device @p device, driven by
    /// @p driver_version; the vendor adds its name and its architecture.
    template <Vendor Type>
    [[nodiscard]] GpuBackend::GpuTraits read_traits(const typename Type::Api& api, int device,
                                                    std::string driver_version)
    {
        using Attribute = typename Type::Attribute;
        const auto ask = [&](Attribute attribute)
        {
            return read_attribute<Type>(api, attribute, device);
        };
        std::array<char, 256> name{};
        std::size_t memory = 0;
        static_cast<void>(
            api.device_get_name(name.data(), static_cast<int>(name.size() - 1), device));
        static_cast<void>(api.device_total_mem(&memory, device));

        GpuBackend::GpuTraits traits;
        traits.name = name.data();
        traits.driver_version = std::move(driver_version);
        traits.pci_address = read_pci_address<Type>(api, device);
        traits.uuid = read_uuid<Type>(api, device);
        traits.tells_free_memory = true;
        traits.compute_units = ask(Attribute::ComputeUnits);
        traits.clock_mhz = ask(Attribute::ClockRate) / K_KILOHERTZ_PER_MEGAHERTZ;
        traits.memory_clock_mhz = ask(Attribute::MemoryClockRate) / K_KILOHERTZ_PER_MEGAHERTZ;
        traits.memory_bus_bits = ask(Attribute::MemoryBusWidth);
        traits.memory_bytes = memory;
        traits.allocation_bytes = memory;
        traits.cache_bytes = ask(Attribute::CacheSize);
        traits.local_memory_bytes = ask(Attribute::LocalMemory);
        traits.group_items = ask(Attribute::GroupItems);
        traits.group_sizes = {ask(Attribute::GroupSizeZ), ask(Attribute::GroupSizeY),
                              ask(Attribute::GroupSizeX)};
        traits.corrects_errors = ask(Attribute::CorrectsErrors) != 0;
        traits.shares_host_memory = ask(Attribute::IsIntegrated) != 0;
        traits.has_shared_memory = ask(Attribute::HasManagedMemory) != 0;
        traits.has_concurrent_shared_memory = ask(Attribute::HasConcurrentAccess) != 0;
        traits.has_host_atomics = ask(Attribute::HasHostAtomics) != 0;
        traits.reaches_system_memory = ask(Attribute::ReachesSystemMemory) != 0;
        traits.memory_kinds = {GpuBackend::platform_memory_kind()};
        return traits;
    }
} // namespace SushiSYCL::CudaInterface
