/**************************************************************************/
/* gpu_traits.cpp                                                         */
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
 * @file gpu_traits.cpp
 * @brief Answers the queries of the runtime from what a driver told.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#include <SushiSYCL/gpu_driver/gpu_traits.hpp>

#include <algorithm>
#include <vector>

#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/vector_queries.hpp>
#include <SushiSYCL/external_resources/external_resource_queries.hpp>
#include <SushiSYCL/group_progress/progress_queries.hpp>
#include <SushiSYCL/intel_device_info/intel_aspects.hpp>
#include <SushiSYCL/intel_device_info/intel_device_queries.hpp>
#include <SushiSYCL/matrix_products/matrix_product_queries.hpp>
#include <SushiSYCL/target_contract/gpu_range_group.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL::GpuBackend
{
    namespace
    {
        /// @brief Counts the bytes of a line of the last cache of a GPU.
        constexpr std::uint64_t K_CACHE_LINE_BYTES = 128;

        /// @brief Counts the groups of a plain range one processor holds at a time.
        constexpr std::uint64_t K_RANGE_GROUPS_PER_UNIT = 8;

        /// @brief Returns the smallest size of a sub-group, or 1 when none is known.
        std::uint64_t smallest_sub_group(const GpuTraits& traits) noexcept
        {
            const auto smallest = std::ranges::min_element(traits.sub_group_sizes);
            return smallest == traits.sub_group_sizes.end() ? 1
                                                            : std::max<std::uint64_t>(*smallest, 1);
        }

        /// @brief Returns the numbers of every memory order.
        std::vector<std::uint64_t> every_order()
        {
            std::vector<std::uint64_t> numbers;
            for (const MemoryOrder order :
                 {MemoryOrder::Relaxed, MemoryOrder::Acquire, MemoryOrder::Release,
                  MemoryOrder::AcquireRelease, MemoryOrder::Sequential})
            {
                numbers.push_back(static_cast<std::uint64_t>(order));
            }
            return numbers;
        }

        /// @brief Returns the numbers of every memory scope.
        std::vector<std::uint64_t> every_scope()
        {
            std::vector<std::uint64_t> numbers;
            for (const MemoryScope scope :
                 {MemoryScope::WorkItem, MemoryScope::SubGroup, MemoryScope::WorkGroup,
                  MemoryScope::Device, MemoryScope::System})
            {
                numbers.push_back(static_cast<std::uint64_t>(scope));
            }
            return numbers;
        }

        /// @brief Adds what tells the device from every other to @p facts.
        void add_identity(Runtime::DeviceFacts& facts, const GpuTraits& traits)
        {
            if (!traits.pci_address.empty())
            {
                facts.set(Runtime::K_PCI_ADDRESS, traits.pci_address)
                    .set(Runtime::K_ASPECT_PCI_ADDRESS, true);
            }
            if (traits.pci_device_id != 0)
            {
                facts.set(Runtime::K_PCI_DEVICE_ID, traits.pci_device_id)
                    .set(Runtime::K_ASPECT_PCI_DEVICE_ID, true);
            }
            if (traits.uuid)
            {
                facts
                    .set(Runtime::K_DEVICE_UUID,
                         std::vector<std::uint64_t>(traits.uuid->begin(), traits.uuid->end()))
                    .set(Runtime::K_ASPECT_DEVICE_UUID, true);
            }
        }

        /// @brief Adds the clock of the memory and the bus to it to @p facts.
        void add_memory_speed(Runtime::DeviceFacts& facts, const GpuTraits& traits)
        {
            if (traits.memory_clock_mhz != 0)
            {
                facts.set(Runtime::K_MEMORY_CLOCK_RATE, traits.memory_clock_mhz)
                    .set(Runtime::K_ASPECT_MEMORY_CLOCK_RATE, true);
            }
            if (traits.memory_bus_bits != 0)
            {
                facts.set(Runtime::K_MEMORY_BUS_WIDTH, traits.memory_bus_bits)
                    .set(Runtime::K_ASPECT_MEMORY_BUS_WIDTH, true);
            }
        }

        /// @brief Adds the widths of vectors to @p facts: 1, since a GPU computes with one number of
        /// a work-item and widens over the sub-group, and 0 for a type it has not.
        void add_vector_widths(Runtime::DeviceFacts& facts, const GpuTraits& traits)
        {
            facts.set(Runtime::K_CHAR_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_SHORT_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_INT_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_LONG_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_LONG_LONG_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_FLOAT_VECTOR_WIDTH, std::uint64_t{1})
                .set(Runtime::K_DOUBLE_VECTOR_WIDTH, std::uint64_t{traits.has_fp64 ? 1U : 0U})
                .set(Runtime::K_HALF_VECTOR_WIDTH, std::uint64_t{traits.has_fp16 ? 1U : 0U});
        }

        /// @brief Returns the numbers of @p kinds.
        template <typename Kind>
        std::vector<std::uint64_t> numbers_of(const std::vector<Kind>& kinds)
        {
            std::vector<std::uint64_t> numbers;
            for (const Kind kind : kinds)
            {
                numbers.push_back(static_cast<std::uint64_t>(kind));
            }
            return numbers;
        }

        /// @brief Adds the features of the types the device computes with to @p facts.
        void add_float_features(Runtime::DeviceFacts& facts, const GpuTraits& traits)
        {
            const std::vector<std::uint64_t> none;
            facts.set(Runtime::K_HALF_FEATURES, traits.has_fp16 ? traits.half_features : none)
                .set(Runtime::K_SINGLE_FEATURES, traits.single_features)
                .set(Runtime::K_DOUBLE_FEATURES, traits.has_fp64 ? traits.double_features : none);
        }

        /// @brief Adds what the device takes from other interfaces to @p facts.
        void add_imports(Runtime::DeviceFacts& facts, const GpuTraits& traits)
        {
            facts.set(Runtime::K_EXTERNAL_MEMORY_KINDS, numbers_of(traits.memory_kinds))
                .set(Runtime::K_ASPECT_EXTERNAL_MEMORY, !traits.memory_kinds.empty())
                .set(Runtime::K_EXTERNAL_SEMAPHORE_KINDS, numbers_of(traits.semaphore_kinds))
                .set(Runtime::K_ASPECT_EXTERNAL_SEMAPHORE, !traits.semaphore_kinds.empty());
        }

        /// @brief Adds the counts of an Intel GPU's parts to @p facts.
        void add_units(Runtime::DeviceFacts& facts, const IntelUnits& units)
        {
            facts.set(Runtime::K_UNIT_WIDTH, units.width)
                .set(Runtime::K_ASPECT_UNIT_WIDTH, true)
                .set(Runtime::K_UNIT_THREADS, units.threads)
                .set(Runtime::K_ASPECT_UNIT_THREADS, true)
                .set(Runtime::K_UNITS, units.subslice_units * units.slice_subslices * units.slices)
                .set(Runtime::K_ASPECT_UNITS, true)
                .set(Runtime::K_SUBSLICE_UNITS, units.subslice_units)
                .set(Runtime::K_ASPECT_SUBSLICE_UNITS, true)
                .set(Runtime::K_SLICE_SUBSLICES, units.slice_subslices)
                .set(Runtime::K_ASPECT_SLICE_SUBSLICES, true)
                .set(Runtime::K_SLICES, units.slices)
                .set(Runtime::K_ASPECT_SLICES, true);
        }
    } // namespace

    Runtime::DeviceFacts gpu_facts(const GpuTraits& traits)
    {
        Runtime::DeviceFacts facts;
        facts.set(Runtime::K_DEVICE_KIND, Runtime::DeviceKind::Gpu)
            .set(Runtime::K_DEVICE_NAME, traits.name)
            .set(Runtime::K_DEVICE_VENDOR, traits.vendor)
            .set(Runtime::K_VENDOR_ID, traits.vendor_id)
            .set(Runtime::K_DEVICE_VERSION, traits.version)
            .set(Runtime::K_DEVICE_ARCHITECTURE, traits.architecture)
            .set(Runtime::K_DRIVER_VERSION, traits.driver_version)
            .set(Runtime::K_MAX_COMPUTE_UNITS, traits.compute_units)
            .set(Runtime::K_MAX_CLOCK_FREQUENCY, traits.clock_mhz)
            .set(Runtime::K_ADDRESS_BITS, std::uint64_t{64})
            .set(Runtime::K_GLOBAL_MEMORY_SIZE, traits.memory_bytes)
            .set(Runtime::K_CACHE_SIZE, traits.cache_bytes)
            .set(Runtime::K_CACHE_LINE_SIZE, K_CACHE_LINE_BYTES)
            .set(Runtime::K_MAX_ALLOCATION_SIZE, traits.allocation_bytes)
            .set(Runtime::K_MAX_KERNEL_OBJECT_SIZE, traits.kernel_object_bytes)
            .set(Runtime::K_CORRECTS_MEMORY_ERRORS, traits.corrects_errors)
            .set(Runtime::K_TIMER_RESOLUTION, traits.timer_step_ns)
            .set(Runtime::K_HOST_UNIFIED_MEMORY, traits.shares_host_memory)
            .set(Runtime::K_MAX_WORK_GROUP_SIZE, traits.group_items)
            .set(Runtime::K_MAX_WORK_ITEM_SIZES,
                 std::vector<std::uint64_t>(traits.group_sizes.begin(), traits.group_sizes.end()))
            .set(Runtime::K_MAX_SUB_GROUPS, traits.group_items / smallest_sub_group(traits))
            .set(Runtime::K_SUB_GROUP_SIZES, traits.sub_group_sizes)
            .set(Runtime::K_RANGE_GROUP_SIZE, std::uint64_t{K_GPU_RANGE_GROUP_SIZE})
            .set(Runtime::K_RANGE_GROUP_COUNT, traits.compute_units * K_RANGE_GROUPS_PER_UNIT)
            .set(Runtime::K_LOCAL_MEMORY_SIZE, traits.local_memory_bytes)
            .set(Runtime::K_HAS_OWN_LOCAL_MEMORY, true)
            .set(Runtime::K_HALF_PRODUCT_EDGE, traits.half_product_edge)
            .set(Runtime::K_ATOMIC_ORDERS, every_order())
            .set(Runtime::K_FENCE_ORDERS, every_order())
            .set(Runtime::K_ATOMIC_SCOPES, every_scope())
            .set(Runtime::K_FENCE_SCOPES, every_scope())
            .set(Runtime::K_ASPECT_FP16, traits.has_fp16)
            .set(Runtime::K_ASPECT_FP64, traits.has_fp64)
            .set(Runtime::K_ASPECT_ATOMIC64, traits.has_atomic64)
            .set(Runtime::K_ASPECT_QUEUE_PROFILING, true)
            .set(Runtime::K_ASPECT_USM_DEVICE, true)
            .set(Runtime::K_ASPECT_USM_HOST, true)
            .set(Runtime::K_ASPECT_USM_ATOMIC_HOST, traits.has_host_atomics)
            .set(Runtime::K_ASPECT_USM_SHARED, traits.has_shared_memory)
            .set(Runtime::K_ASPECT_USM_ATOMIC_SHARED,
                 traits.has_concurrent_shared_memory && traits.has_host_atomics)
            .set(Runtime::K_ASPECT_USM_SYSTEM, traits.reaches_system_memory)
            .set(Runtime::K_ASPECT_FREE_MEMORY, traits.tells_free_memory)
            .set(Runtime::K_WORK_GROUP_PROGRESS,
                 static_cast<std::uint64_t>(traits.work_group_progress))
            .set(Runtime::K_SUB_GROUP_PROGRESS,
                 static_cast<std::uint64_t>(traits.sub_group_progress));
        add_identity(facts, traits);
        add_memory_speed(facts, traits);
        add_vector_widths(facts, traits);
        add_float_features(facts, traits);
        add_imports(facts, traits);
        if (traits.units)
        {
            add_units(facts, *traits.units);
        }
        return facts;
    }
} // namespace SushiSYCL::GpuBackend
