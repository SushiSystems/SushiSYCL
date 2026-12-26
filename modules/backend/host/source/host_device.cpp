/**************************************************************************/
/* host_device.cpp                                                        */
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
 * @file host_device.cpp
 * @brief Defines what the CPU answers as a device.
 * @author Mustafa Garip
 * @see modules/backend/host/README.md
 */

#include "host_device.hpp"

#include <chrono>
#include <climits>
#include <cstddef>
#include <initializer_list>
#include <limits>
#include <new>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include <SushiSYCL/device_architecture/architecture_query.hpp>
#include <SushiSYCL/device_info/core_aspects.hpp>
#include <SushiSYCL/device_info/core_queries.hpp>
#include <SushiSYCL/device_info/float_features.hpp>
#include <SushiSYCL/device_info/vector_queries.hpp>
#include <SushiSYCL/group_progress/progress_guarantee.hpp>
#include <SushiSYCL/group_progress/progress_queries.hpp>
#include <SushiSYCL/logging/log.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_host/group_context.hpp>
#include <SushiSYCL/target_host/host_target.hpp>
#include <SushiSYCL/version/version.hpp>

#include "host_context.hpp"
#include "host_log_category.hpp"
#include "range_chunks.hpp"

namespace SushiSYCL::HostBackend
{
    namespace
    {
        /// @brief Counts the work-items of the largest work-group; each may need a stack of its own.
        constexpr std::uint64_t K_LARGEST_GROUP = 1024;

        /// @brief Counts the bytes of local memory a kernel may plan with: they fit the second cache
        /// of a core, though the memory of the machine is the only limit.
        constexpr std::uint64_t K_LOCAL_MEMORY_BYTES = std::uint64_t{256} * 1024;

        /// @brief Returns @p values as numbers.
        template <typename Enumeration>
        std::vector<std::uint64_t> numbers_of(std::initializer_list<Enumeration> values)
        {
            std::vector<std::uint64_t> numbers;
            for (const Enumeration value : values)
            {
                numbers.push_back(static_cast<std::uint64_t>(value));
            }
            return numbers;
        }

        /// @brief Returns the step of the clock that times markers, at least one nanosecond.
        std::uint64_t clock_resolution()
        {
            using Period = std::chrono::steady_clock::period;
            const std::uint64_t step = Period::num * std::nano::den / Period::den;
            return step == 0 ? 1 : step;
        }

        /// @brief Returns the most bytes one allocation may hold: the machine's memory, or no limit
        /// when the system does not say how much there is.
        std::uint64_t largest_allocation_of(const CpuInfo& cpu)
        {
            return cpu.memory_bytes == 0 ? std::numeric_limits<std::size_t>::max()
                                         : cpu.memory_bytes;
        }

        /// @brief Returns the PCI number of the maker @p vendor, or 0 for one without a number here.
        std::uint64_t vendor_id_of(std::string_view vendor)
        {
            if (vendor == "GenuineIntel")
            {
                return 0x8086;
            }
            return vendor == "AuthenticAMD" ? 0x1022 : 0;
        }

        /// @brief Returns the numbers of every memory order; the memory of a CPU keeps them all.
        std::vector<std::uint64_t> every_order()
        {
            return numbers_of({MemoryOrder::Relaxed, MemoryOrder::Acquire, MemoryOrder::Release,
                               MemoryOrder::AcquireRelease, MemoryOrder::Sequential});
        }

        /// @brief Returns the numbers of every scope; all threads of a CPU see one memory.
        std::vector<std::uint64_t> every_scope()
        {
            return numbers_of({MemoryScope::WorkItem, MemoryScope::SubGroup, MemoryScope::WorkGroup,
                               MemoryScope::Device, MemoryScope::System});
        }

        /// @brief Adds how many numbers of each type a register of @p bytes bytes holds to @p facts.
        void add_vector_widths(Runtime::DeviceFacts& facts, std::uint64_t bytes)
        {
            constexpr std::uint64_t K_HALF_BYTES = 2;
            facts.set(Runtime::K_CHAR_VECTOR_WIDTH, bytes)
                .set(Runtime::K_SHORT_VECTOR_WIDTH, bytes / sizeof(short))
                .set(Runtime::K_INT_VECTOR_WIDTH, bytes / sizeof(int))
                .set(Runtime::K_LONG_VECTOR_WIDTH, bytes / sizeof(long))
                .set(Runtime::K_LONG_LONG_VECTOR_WIDTH, bytes / sizeof(long long))
                .set(Runtime::K_FLOAT_VECTOR_WIDTH, bytes / sizeof(float))
                .set(Runtime::K_DOUBLE_VECTOR_WIDTH, bytes / sizeof(double))
                .set(Runtime::K_HALF_VECTOR_WIDTH, bytes / K_HALF_BYTES);
        }

        /// @brief Adds the features of the types a CPU computes with to @p facts; `half` is computed
        /// as `float` and rounded, which is no fused operation.
        void add_float_features(Runtime::DeviceFacts& facts)
        {
            facts
                .set(Runtime::K_HALF_FEATURES, numbers_of({Runtime::FloatFeature::Denormals,
                                                           Runtime::FloatFeature::InfinityAndNaN,
                                                           Runtime::FloatFeature::RoundToNearest}))
                .set(Runtime::K_SINGLE_FEATURES, Runtime::ieee_single_features())
                .set(Runtime::K_DOUBLE_FEATURES, Runtime::ieee_double_features());
        }

        /// @brief Returns the answers for @p cpu.
        Runtime::DeviceFacts facts_of(const CpuInfo& cpu)
        {
            Runtime::DeviceFacts facts;
            facts.set(Runtime::K_DEVICE_KIND, Runtime::DeviceKind::Cpu)
                .set(Runtime::K_DEVICE_NAME, cpu.name)
                .set(Runtime::K_DEVICE_VENDOR, cpu.vendor)
                .set(Runtime::K_VENDOR_ID, vendor_id_of(cpu.vendor))
                .set(Runtime::K_DEVICE_VERSION, cpu.architecture)
                .set(Runtime::K_DEVICE_ARCHITECTURE, TargetHost::HostTarget::K_ARCHITECTURE)
                .set(Runtime::K_DRIVER_VERSION, std::string(K_VERSION_STRING))
                .set(Runtime::K_MAX_COMPUTE_UNITS, std::uint64_t{cpu.hardware_threads})
                .set(Runtime::K_MAX_CLOCK_FREQUENCY, std::uint64_t{cpu.clock_mhz})
                .set(Runtime::K_ADDRESS_BITS, std::uint64_t{sizeof(void*) * CHAR_BIT})
                .set(Runtime::K_GLOBAL_MEMORY_SIZE, cpu.memory_bytes)
                .set(Runtime::K_CACHE_SIZE, cpu.cache_bytes)
                .set(Runtime::K_CACHE_LINE_SIZE, cpu.cache_line_bytes)
                .set(Runtime::K_MAX_ALLOCATION_SIZE, largest_allocation_of(cpu))
                .set(Runtime::K_MAX_KERNEL_OBJECT_SIZE, std::numeric_limits<std::size_t>::max())
                .set(Runtime::K_CORRECTS_MEMORY_ERRORS, false)
                .set(Runtime::K_TIMER_RESOLUTION, clock_resolution())
                .set(Runtime::K_HOST_UNIFIED_MEMORY, true)
                .set(Runtime::K_MAX_WORK_GROUP_SIZE, K_LARGEST_GROUP)
                .set(Runtime::K_MAX_WORK_ITEM_SIZES, std::vector<std::uint64_t>(3, K_LARGEST_GROUP))
                .set(Runtime::K_MAX_SUB_GROUPS, K_LARGEST_GROUP / TargetHost::K_SUB_GROUP_SIZE)
                .set(Runtime::K_SUB_GROUP_SIZES,
                     std::vector<std::uint64_t>{TargetHost::K_SUB_GROUP_SIZE})
                .set(Runtime::K_RANGE_GROUP_SIZE,
                     std::uint64_t{TargetHost::HostTarget::K_RANGE_GROUP_SIZE})
                .set(Runtime::K_RANGE_GROUP_COUNT, range_chunks_for(cpu.hardware_threads))
                .set(Runtime::K_LOCAL_MEMORY_SIZE, K_LOCAL_MEMORY_BYTES)
                .set(Runtime::K_HAS_OWN_LOCAL_MEMORY, false)
                .set(Runtime::K_ATOMIC_ORDERS, every_order())
                .set(Runtime::K_FENCE_ORDERS, every_order())
                .set(Runtime::K_ATOMIC_SCOPES, every_scope())
                .set(Runtime::K_FENCE_SCOPES, every_scope())
                .set(Runtime::K_WORK_GROUP_PROGRESS,
                     static_cast<std::uint64_t>(Runtime::ProgressGuarantee::Parallel))
                .set(Runtime::K_ASPECT_FP16, true)
                .set(Runtime::K_ASPECT_FP64, true)
                .set(Runtime::K_ASPECT_ATOMIC64, true)
                .set(Runtime::K_ASPECT_QUEUE_PROFILING, true)
                .set(Runtime::K_ASPECT_USM_DEVICE, true)
                .set(Runtime::K_ASPECT_USM_HOST, true)
                .set(Runtime::K_ASPECT_USM_ATOMIC_HOST, true)
                .set(Runtime::K_ASPECT_USM_SHARED, true)
                .set(Runtime::K_ASPECT_USM_ATOMIC_SHARED, true)
                .set(Runtime::K_ASPECT_USM_SYSTEM, true);
            add_vector_widths(facts, cpu.vector_bytes);
            add_float_features(facts);
            return facts;
        }
    } // namespace

    HostDevice::HostDevice(const CpuInfo& cpu)
        : worker_count_(cpu.hardware_threads),
          largest_allocation_(largest_allocation_of(cpu)),
          facts_(facts_of(cpu))
    {
    }

    std::optional<Runtime::DeviceValue> HostDevice::query(std::string_view name) const
    {
        return facts_.find(name);
    }

    Result<std::unique_ptr<Runtime::Context>> HostDevice::open_context()
    {
        try
        {
            return std::unique_ptr<Runtime::Context>(
                std::make_unique<HostContext>(worker_count_, largest_allocation_));
        }
        catch (const std::bad_alloc&)
        {
            return Status::OutOfHostMemory;
        }
        catch (const std::system_error& error)
        {
            SY_LOG_ERROR(K_HOST_LOG_CATEGORY,
                         "cannot start {} worker threads: {}; the device "
                         "stays closed",
                         worker_count_, error.what());
            return Status::BackendFailure;
        }
    }
} // namespace SushiSYCL::HostBackend
