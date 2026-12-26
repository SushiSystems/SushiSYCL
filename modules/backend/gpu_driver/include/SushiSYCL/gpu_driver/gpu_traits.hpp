/**************************************************************************/
/* gpu_traits.hpp                                                         */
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
 * @file gpu_traits.hpp
 * @brief Declares what a GPU plugin reads about a device, and the answers that follow from it.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <SushiSYCL/device_info/device_facts.hpp>
#include <SushiSYCL/device_info/float_features.hpp>
#include <SushiSYCL/external_resources/external_memory_kind.hpp>
#include <SushiSYCL/external_resources/external_semaphore_kind.hpp>
#include <SushiSYCL/group_progress/progress_guarantee.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Counts the parts of an Intel GPU.
    struct IntelUnits
    {
            std::uint64_t width = 0;           /**< Is the width of a unit's arithmetic. */
            std::uint64_t threads = 0;         /**< Counts the threads of a unit. */
            std::uint64_t subslice_units = 0;  /**< Counts the units of a subslice. */
            std::uint64_t slice_subslices = 0; /**< Counts the subslices of a slice. */
            std::uint64_t slices = 0;          /**< Counts the slices. */
    };

    /// @brief Returns the features of `half` a GPU has that does not tell them: its instructions
    /// round to the nearest number alone.
    [[nodiscard]] inline std::vector<std::uint64_t> gpu_half_features()
    {
        return {static_cast<std::uint64_t>(Runtime::FloatFeature::Denormals),
                static_cast<std::uint64_t>(Runtime::FloatFeature::InfinityAndNaN),
                static_cast<std::uint64_t>(Runtime::FloatFeature::RoundToNearest),
                static_cast<std::uint64_t>(Runtime::FloatFeature::FusedMultiplyAdd)};
    }

    /// @brief Holds what the driver tells about one GPU.
    struct GpuTraits
    {
            std::string name;                                 /**< Names the device. */
            std::string vendor;                               /**< Names its maker. */
            std::uint64_t vendor_id = 0;                      /**< Is the maker's PCI number. */
            std::string version;                              /**< Names its architecture. */
            std::uint64_t architecture = 0;                   /**< Is its number, or 0. */
            std::string driver_version;                       /**< Names the driver. */
            std::string pci_address;                          /**< Is its place, or empty. */
            std::uint64_t pci_device_id = 0;                  /**< Is the model's number, or 0. */
            std::optional<std::array<std::uint8_t, 16>> uuid; /**< Names this one device. */
            std::optional<IntelUnits> units;                  /**< Counts an Intel GPU's parts. */
            std::uint64_t compute_units = 0;                  /**< Counts its processors. */
            std::uint64_t clock_mhz = 0;                      /**< Is its frequency, or 0. */
            std::uint64_t memory_bytes = 0;                   /**< Counts its memory. */
            std::uint64_t memory_clock_mhz = 0;               /**< Is its memory's, or 0. */
            std::uint64_t memory_bus_bits = 0;                /**< Is the bus to it, or 0. */
            std::uint64_t allocation_bytes = 0;               /**< Limits one allocation. */
            std::uint64_t cache_bytes = 0;                    /**< Counts its last cache. */
            std::uint64_t local_memory_bytes = 0;             /**< Counts a group's local memory. */
            std::uint64_t group_items = 0;                    /**< Limits the items of a group. */
            std::array<std::uint64_t, 3> group_sizes{};       /**< Limits them per dimension. */
            std::vector<std::uint64_t> sub_group_sizes{32}; /**< Lists the sizes of a sub-group. */
            std::uint64_t half_product_edge = 0;            /**< Is `K_HALF_PRODUCT_EDGE`. */
            std::uint64_t kernel_object_bytes = 0;          /**< Limits what a kernel captures. */
            std::vector<std::uint64_t> half_features =
                gpu_half_features(); /**< Lists what `half` keeps, as `FloatFeature`. */
            std::vector<std::uint64_t> single_features =
                Runtime::ieee_single_features(); /**< Lists what `float` keeps. */
            std::vector<std::uint64_t> double_features =
                Runtime::ieee_double_features(); /**< Lists what `double` keeps. */
            std::uint64_t timer_step_ns = 0;                /**< Is the step of its events. */
            bool has_fp16 = true;                           /**< Computes with 16-bit numbers. */
            bool has_fp64 = true;                           /**< Computes with `double`. */
            bool has_atomic64 = true;                       /**< Updates 8 bytes atomically. */
            bool corrects_errors = false;                   /**< Has memory that does. */
            bool shares_host_memory = false;                /**< Has no memory of its own. */
            bool has_shared_memory = false;                 /**< Offers shared USM. */
            bool has_concurrent_shared_memory = false;      /**< Reaches it beside the host. */
            bool has_host_atomics = false;                  /**< Updates host memory atomically. */
            bool reaches_system_memory = false;             /**< Reads what `malloc` gave. */
            bool tells_free_memory = false;                 /**< Answers `K_FREE_MEMORY`. */
            Runtime::ProgressGuarantee work_group_progress =
                Runtime::ProgressGuarantee::WeaklyParallel; /**< Is of any launch's groups. */
            Runtime::ProgressGuarantee sub_group_progress =
                Runtime::ProgressGuarantee::WeaklyParallel; /**< Is of a group's sub-groups. */
            std::vector<Runtime::ExternalMemoryKind> memory_kinds; /**< Lists what it imports. */
            std::vector<Runtime::ExternalSemaphoreKind>
                semaphore_kinds; /**< Lists what it imports. */
    };

    /// @brief Returns the answers of a device with @p traits.
    [[nodiscard]] Runtime::DeviceFacts gpu_facts(const GpuTraits& traits);
} // namespace SushiSYCL::GpuBackend
