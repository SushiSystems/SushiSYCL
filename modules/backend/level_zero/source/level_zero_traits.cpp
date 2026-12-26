/**************************************************************************/
/* level_zero_traits.cpp                                                  */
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
 * @file level_zero_traits.cpp
 * @brief Asks Level Zero about a GPU.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#include "level_zero_traits.hpp"

#include <algorithm>
#include <cstdint>
#include <format>
#include <utility>
#include <vector>

#include <SushiSYCL/target_contract/architecture_number.hpp>
#include <SushiSYCL/target_spirv/spirv_kernel_object.hpp>

#include "importable_kinds.hpp"

namespace SushiSYCL::LevelZeroBackend
{
    namespace
    {
        /// @brief Returns the list @p ask fills, or an empty one when the driver refuses it.
        template <typename Properties, typename Ask>
        std::vector<Properties> list_of(Ask ask, void* device)
        {
            std::uint32_t count = 0;
            if (ask(device, &count, nullptr) != 0)
            {
                return {};
            }
            std::vector<Properties> properties(count);
            if (ask(device, &count, properties.data()) != 0)
            {
                return {};
            }
            properties.resize(count);
            return properties;
        }

        /// @brief Adds what the driver tells about the memories of @p device to @p traits: all
        /// their bytes, and the slowest clock and the narrowest bus among them.
        void read_memories(const LevelZeroApi& api, void* device, GpuBackend::GpuTraits& traits)
        {
            const std::vector<DeviceMemoryProperties> memories =
                list_of<DeviceMemoryProperties>(api.device_get_memory_properties, device);
            if (memories.empty())
            {
                return;
            }
            traits.memory_clock_mhz =
                std::ranges::min(memories, {}, &DeviceMemoryProperties::clock_rate).clock_rate;
            traits.memory_bus_bits =
                std::ranges::min(memories, {}, &DeviceMemoryProperties::bus_width).bus_width;
            for (const DeviceMemoryProperties& memory : memories)
            {
                traits.memory_bytes += memory.bytes;
            }
        }

        /// @brief Returns the bytes of the largest cache of @p device.
        std::uint64_t cache_of(const LevelZeroApi& api, void* device)
        {
            std::uint64_t bytes = 0;
            for (const DeviceCacheProperties& cache :
                 list_of<DeviceCacheProperties>(api.device_get_cache_properties, device))
            {
                bytes = std::max<std::uint64_t>(bytes, cache.bytes);
            }
            return bytes;
        }

        /// @brief Returns the number of the architecture of @p device, or 0 for a driver that does
        /// not tell the version of the graphics.
        std::uint64_t architecture_of(const LevelZeroApi& api, void* device)
        {
            DeviceIpVersion graphics;
            DeviceProperties properties;
            properties.next = &graphics;
            const int result = api.device_get_properties(device, &properties);
            const std::uint32_t version = graphics.version;
            return result != 0 || version == 0
                       ? 0
                       : architecture_number(ArchitectureFamily::Intel, version >> 22,
                                             version >> 14 & 0xff, version & 0x3f);
        }

        /// @brief Returns the place of @p device on the PCI bus, or an empty text.
        std::string pci_address_of(const LevelZeroApi& api, void* device)
        {
            PciProperties place;
            return api.device_get_pci_properties(device, &place) == 0
                       ? std::format("{:04x}:{:02x}:{:02x}.{:x}", place.domain, place.bus,
                                     place.device, place.function)
                       : std::string();
        }

        /// @brief Returns the time of one tick of a timer of @p frequency, rounded up.
        std::uint64_t nanoseconds_per_tick(std::uint64_t frequency) noexcept
        {
            constexpr std::uint64_t K_SECOND = 1'000'000'000;
            return frequency == 0 ? K_SECOND : (K_SECOND + frequency - 1) / frequency;
        }

        /// @brief Returns the numbers of the bits @p flags holds; Level Zero counts the features of
        /// arithmetic as `FloatFeature` does.
        std::vector<std::uint64_t> features_of(std::uint32_t flags)
        {
            std::vector<std::uint64_t> features;
            for (std::uint64_t feature = 0; flags >> feature != 0; ++feature)
            {
                if ((flags >> feature & 1) != 0)
                {
                    features.push_back(feature);
                }
            }
            return features;
        }

        /// @brief Returns whether @p capabilities hold every bit of @p wanted.
        bool has_all(std::uint32_t capabilities, std::uint32_t wanted) noexcept
        {
            return (capabilities & wanted) == wanted;
        }
    } // namespace

    GpuBackend::GpuTraits read_level_zero_traits(const LevelZeroApi& api, void* device,
                                                 const DeviceProperties& properties,
                                                 std::string driver_version)
    {
        // A question the driver refuses leaves its answers at zero, which offers nothing.
        DeviceComputeProperties compute;
        static_cast<void>(api.device_get_compute_properties(device, &compute));
        DeviceModuleProperties module;
        static_cast<void>(api.device_get_module_properties(device, &module));
        DeviceMemoryAccess access;
        static_cast<void>(api.device_get_memory_access(device, &access));

        GpuBackend::GpuTraits traits;
        traits.name = properties.name.data();
        constexpr std::uint32_t K_INTEL = 0x8086;
        traits.vendor = properties.vendor_id == K_INTEL ? "Intel Corporation" : "unknown";
        traits.vendor_id = properties.vendor_id;
        traits.version = "device " + std::to_string(properties.device_id);
        traits.architecture = architecture_of(api, device);
        traits.driver_version = std::move(driver_version);
        traits.pci_address = pci_address_of(api, device);
        traits.pci_device_id = properties.device_id;
        traits.uuid = properties.uuid;
        traits.units = {.width = properties.unit_width,
                        .threads = properties.unit_threads,
                        .subslice_units = properties.subslice_units,
                        .slice_subslices = properties.slice_subslices,
                        .slices = properties.slices};
        traits.compute_units = std::uint64_t{properties.subslice_units} *
                               properties.slice_subslices * properties.slices;
        traits.clock_mhz = properties.clock_rate;
        read_memories(api, device, traits);
        traits.allocation_bytes = properties.allocation_bytes;
        traits.cache_bytes = cache_of(api, device);
        traits.local_memory_bytes = compute.local_memory_bytes;
        traits.group_items = compute.group_items;
        traits.group_sizes = {compute.group_sizes[2], compute.group_sizes[1],
                              compute.group_sizes[0]};
        const auto* const sizes = compute.sub_group_sizes.data();
        traits.sub_group_sizes.assign(
            sizes, sizes + std::min<std::size_t>(compute.sub_group_size_count,
                                                 compute.sub_group_sizes.size()));
        traits.timer_step_ns = nanoseconds_per_tick(properties.timer_frequency);
        traits.has_fp16 = has_all(module.flags, K_MODULE_FP16);
        traits.has_fp64 = has_all(module.flags, K_MODULE_FP64);
        traits.has_atomic64 = has_all(module.flags, K_MODULE_ATOMIC64);
        traits.kernel_object_bytes = std::min<std::uint64_t>(
            module.argument_bytes, TargetSpirv::K_SPIRV_KERNEL_OBJECT_BYTES);
        traits.half_features = features_of(module.float_flags[0]);
        traits.single_features = features_of(module.float_flags[1]);
        traits.double_features = features_of(module.float_flags[2] & ~K_FLOAT_DIVIDES);
        traits.corrects_errors = has_all(properties.flags, K_DEVICE_CORRECTS);
        traits.shares_host_memory = has_all(properties.flags, K_DEVICE_INTEGRATED);
        traits.has_shared_memory = has_all(access.shared, K_ACCESS_READ_WRITE);
        traits.has_concurrent_shared_memory =
            has_all(access.shared, K_ACCESS_TOGETHER | K_ACCESS_ATOMIC);
        traits.has_host_atomics = has_all(access.host, K_ACCESS_ATOMIC);
        traits.reaches_system_memory = has_all(access.system, K_ACCESS_READ_WRITE);
        traits.memory_kinds = importable_memory(api, device);
        traits.work_group_progress = Runtime::ProgressGuarantee::Parallel;
        traits.sub_group_progress = Runtime::ProgressGuarantee::Concurrent;
        return traits;
    }
} // namespace SushiSYCL::LevelZeroBackend
