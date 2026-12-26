/**************************************************************************/
/* core_queries.hpp                                                       */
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
 * @file core_queries.hpp
 * @brief Declares the keys of the queries SYCL 2020 asks of a device.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include <SushiSYCL/device_info/device_kind.hpp>
#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks what kind of processor the device is.
    inline constexpr DeviceQuery<DeviceKind> K_DEVICE_KIND{"device_type"};

    /// @brief Asks for the name of the device.
    inline constexpr DeviceQuery<std::string> K_DEVICE_NAME{"name"};

    /// @brief Asks for the maker of the device.
    inline constexpr DeviceQuery<std::string> K_DEVICE_VENDOR{"vendor"};

    /// @brief Asks for the number the PCI consortium gave the maker, or 0 for a maker without one.
    inline constexpr DeviceQuery<std::uint64_t> K_VENDOR_ID{"vendor_id"};

    /// @brief Asks for the version of the device in the words of its backend, such as `8.6` for the
    /// compute capability of an NVIDIA GPU.
    inline constexpr DeviceQuery<std::string> K_DEVICE_VERSION{"version"};

    /// @brief Asks for the version of the software that drives the device.
    inline constexpr DeviceQuery<std::string> K_DRIVER_VERSION{"driver_version"};

    /// @brief Asks how many units of the device compute at once.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_COMPUTE_UNITS{"max_compute_units"};

    /// @brief Asks for the highest frequency of the device's clock, in MHz, or 0.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_CLOCK_FREQUENCY{"max_clock_frequency"};

    /// @brief Asks for the size of a pointer of the device, in bits.
    inline constexpr DeviceQuery<std::uint64_t> K_ADDRESS_BITS{"address_bits"};

    /// @brief Asks for the size of the device's memory, in bytes.
    inline constexpr DeviceQuery<std::uint64_t> K_GLOBAL_MEMORY_SIZE{"global_mem_size"};

    /// @brief Asks for the size of the cache in front of that memory, in bytes, or 0.
    inline constexpr DeviceQuery<std::uint64_t> K_CACHE_SIZE{"global_mem_cache_size"};

    /// @brief Asks for the size of a line of that cache, in bytes, or 0.
    inline constexpr DeviceQuery<std::uint64_t> K_CACHE_LINE_SIZE{"global_mem_cache_line_size"};

    /// @brief Asks for the largest single allocation, in bytes.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_ALLOCATION_SIZE{"max_mem_alloc_size"};

    /// @brief Asks for the most bytes the object of a kernel, with all it captures, may have.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_KERNEL_OBJECT_SIZE{"max_parameter_size"};

    /// @brief Asks whether every access to the device's memory corrects errors.
    inline constexpr DeviceQuery<bool> K_CORRECTS_MEMORY_ERRORS{"error_correction_support"};

    /// @brief Asks for the step of the device's clock, in nanoseconds.
    inline constexpr DeviceQuery<std::uint64_t> K_TIMER_RESOLUTION{"profiling_timer_resolution"};

    /// @brief Asks how many work-items a work-group holds at most.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_WORK_GROUP_SIZE{"max_work_group_size"};

    /// @brief Asks how many work-items each of the three dimensions of a work-group holds at most; the
    /// last dimension varies fastest.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_MAX_WORK_ITEM_SIZES{
        "max_work_item_sizes"};

    /// @brief Asks how many sub-groups a work-group holds at most.
    inline constexpr DeviceQuery<std::uint64_t> K_MAX_SUB_GROUPS{"max_num_sub_groups"};

    /// @brief Asks which sizes a sub-group may have.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_SUB_GROUP_SIZES{"sub_group_sizes"};

    /// @brief Asks how many work-items a group has that serves a plain range: `K_RANGE_GROUP_SIZE` of
    /// the target the kernels of the device are compiled for.
    inline constexpr DeviceQuery<std::uint64_t> K_RANGE_GROUP_SIZE{"range_group_size"};

    /// @brief Asks how many such groups keep the device busy.
    inline constexpr DeviceQuery<std::uint64_t> K_RANGE_GROUP_COUNT{"range_group_count"};

    /// @brief Asks for the size of a work-group's local memory, in bytes.
    inline constexpr DeviceQuery<std::uint64_t> K_LOCAL_MEMORY_SIZE{"local_mem_size"};

    /// @brief Asks whether local memory is a memory of its own, apart from the device's.
    inline constexpr DeviceQuery<bool> K_HAS_OWN_LOCAL_MEMORY{"has_own_local_memory"};

    /// @brief Asks which orders an atomic operation takes, as numbers of `MemoryOrder`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_ATOMIC_ORDERS{
        "atomic_memory_order_capabilities"};

    /// @brief Asks which orders a fence takes, as numbers of `MemoryOrder`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_FENCE_ORDERS{
        "atomic_fence_order_capabilities"};

    /// @brief Asks which scopes an atomic operation takes, as numbers of `MemoryScope`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_ATOMIC_SCOPES{
        "atomic_memory_scope_capabilities"};

    /// @brief Asks which scopes a fence takes, as numbers of `MemoryScope`.
    inline constexpr DeviceQuery<std::vector<std::uint64_t>> K_FENCE_SCOPES{
        "atomic_fence_scope_capabilities"};

    /// @brief Asks whether the device and the host share one memory.
    inline constexpr DeviceQuery<bool> K_HOST_UNIFIED_MEMORY{"host_unified_memory"};
} // namespace SushiSYCL::Runtime
