/**************************************************************************/
/* intel_device_queries.hpp                                               */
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
 * @file intel_device_queries.hpp
 * @brief Declares the questions behind the device descriptors of the Intel extension.
 * @author Mustafa Garip
 * @see modules/runtime/intel_device_info/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks for the place on the PCI bus, such as `0000:0a:00.0`.
    inline constexpr DeviceQuery<std::string> K_PCI_ADDRESS{"pci_address"};

    /// @brief Asks for the PCI number of the model.
    inline constexpr DeviceQuery<std::uint64_t> K_PCI_DEVICE_ID{"pci_device_id"};

    /// @brief Asks for the 16 bytes that name this one device, each a number.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_DEVICE_UUID{"device_uuid"};

    /// @brief Asks how many bytes of device memory are free now.
    inline constexpr DeviceQuery<std::uint64_t> K_FREE_MEMORY{"free_memory"};

    /// @brief Asks for the highest frequency of the memory's clock, in MHz.
    inline constexpr DeviceQuery<std::uint64_t> K_MEMORY_CLOCK_RATE{"memory_clock_rate"};

    /// @brief Asks for the width of the bus to the memory, in bits.
    inline constexpr DeviceQuery<std::uint64_t> K_MEMORY_BUS_WIDTH{"memory_bus_width"};

    /// @brief Asks for the width of the arithmetic of an execution unit.
    inline constexpr DeviceQuery<std::uint64_t> K_UNIT_WIDTH{"gpu_eu_simd_width"};

    /// @brief Asks how many threads an execution unit holds.
    inline constexpr DeviceQuery<std::uint64_t> K_UNIT_THREADS{"gpu_hw_threads_per_eu"};

    /// @brief Counts the execution units.
    inline constexpr DeviceQuery<std::uint64_t> K_UNITS{"gpu_eu_count"};

    /// @brief Counts the execution units of a subslice.
    inline constexpr DeviceQuery<std::uint64_t> K_SUBSLICE_UNITS{"gpu_eu_count_per_subslice"};

    /// @brief Counts the subslices of a slice.
    inline constexpr DeviceQuery<std::uint64_t> K_SLICE_SUBSLICES{"gpu_subslices_per_slice"};

    /// @brief Counts the slices.
    inline constexpr DeviceQuery<std::uint64_t> K_SLICES{"gpu_slices"};
} // namespace SushiSYCL::Runtime
