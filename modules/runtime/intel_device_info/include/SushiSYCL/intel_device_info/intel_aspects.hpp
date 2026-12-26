/**************************************************************************/
/* intel_aspects.hpp                                                      */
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
 * @file intel_aspects.hpp
 * @brief Declares the aspects that say which questions of the Intel extension a device answers.
 * @author Mustafa Garip
 * @see modules/runtime/intel_device_info/README.md
 */

#pragma once

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks whether `K_PCI_ADDRESS` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_PCI_ADDRESS{"aspect::ext_intel_pci_address"};

    /// @brief Asks whether `K_PCI_DEVICE_ID` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_PCI_DEVICE_ID{"aspect::ext_intel_device_id"};

    /// @brief Asks whether `K_DEVICE_UUID` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_DEVICE_UUID{"aspect::ext_intel_device_info_uuid"};

    /// @brief Asks whether `K_FREE_MEMORY` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_FREE_MEMORY{"aspect::ext_intel_free_memory"};

    /// @brief Asks whether `K_MEMORY_CLOCK_RATE` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_MEMORY_CLOCK_RATE{
        "aspect::ext_intel_memory_clock_rate"};

    /// @brief Asks whether `K_MEMORY_BUS_WIDTH` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_MEMORY_BUS_WIDTH{
        "aspect::ext_intel_memory_bus_width"};

    /// @brief Asks whether `K_UNIT_WIDTH` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_UNIT_WIDTH{"aspect::ext_intel_gpu_eu_simd_width"};

    /// @brief Asks whether `K_UNIT_THREADS` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_UNIT_THREADS{
        "aspect::ext_intel_gpu_hw_threads_per_eu"};

    /// @brief Asks whether `K_UNITS` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_UNITS{"aspect::ext_intel_gpu_eu_count"};

    /// @brief Asks whether `K_SUBSLICE_UNITS` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_SUBSLICE_UNITS{
        "aspect::ext_intel_gpu_eu_count_per_subslice"};

    /// @brief Asks whether `K_SLICE_SUBSLICES` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_SLICE_SUBSLICES{
        "aspect::ext_intel_gpu_subslices_per_slice"};

    /// @brief Asks whether `K_SLICES` has an answer.
    inline constexpr DeviceQuery<bool> K_ASPECT_SLICES{"aspect::ext_intel_gpu_slices"};
} // namespace SushiSYCL::Runtime
