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
#include <string>
#include <vector>

#include <SushiSYCL/device_info/device_facts.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Holds what the driver tells about one GPU.
    struct GpuTraits
    {
            std::string name;                               /**< Names the device. */
            std::string vendor;                             /**< Names its maker. */
            std::uint64_t vendor_id = 0;                    /**< Is the maker's PCI number. */
            std::string version;                            /**< Names its architecture. */
            std::string driver_version;                     /**< Names the driver. */
            std::uint64_t compute_units = 0;                /**< Counts its processors. */
            std::uint64_t memory_bytes = 0;                 /**< Counts its memory. */
            std::uint64_t allocation_bytes = 0;             /**< Limits one allocation. */
            std::uint64_t cache_bytes = 0;                  /**< Counts its last cache. */
            std::uint64_t local_memory_bytes = 0;           /**< Counts a group's local memory. */
            std::uint64_t group_items = 0;                  /**< Limits the items of a group. */
            std::array<std::uint64_t, 3> group_sizes{};     /**< Limits them per dimension. */
            std::vector<std::uint64_t> sub_group_sizes{32}; /**< Lists the sizes of a sub-group. */
            std::uint64_t half_product_edge = 0;            /**< Is `K_HALF_PRODUCT_EDGE`. */
            std::uint64_t timer_step_ns = 0;                /**< Is the step of its events. */
            bool has_fp16 = true;                           /**< Computes with 16-bit numbers. */
            bool has_fp64 = true;                           /**< Computes with `double`. */
            bool has_atomic64 = true;                       /**< Updates 8 bytes atomically. */
            bool shares_host_memory = false;                /**< Has no memory of its own. */
            bool has_shared_memory = false;                 /**< Offers shared USM. */
            bool has_concurrent_shared_memory = false;      /**< Reaches it beside the host. */
            bool has_host_atomics = false;                  /**< Updates host memory atomically. */
            bool reaches_system_memory = false;             /**< Reads what `malloc` gave. */
    };

    /// @brief Returns the answers of a device with @p traits.
    [[nodiscard]] Runtime::DeviceFacts gpu_facts(const GpuTraits& traits);
} // namespace SushiSYCL::GpuBackend
