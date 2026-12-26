/**************************************************************************/
/* aspect.hpp                                                             */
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
 * @file aspect.hpp
 * @brief Declares the features a device may have.
 * @author Mustafa Garip
 * @see modules/api/devices/README.md
 */

#pragma once

#include <cstddef>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Names a feature of a device.
        enum class aspect : unsigned int
        {
            cpu,                               /**< It is a CPU. */
            gpu,                               /**< It is a GPU. */
            accelerator,                       /**< It is another processor. */
            custom,                            /**< It runs fixed functions only. */
            emulated,                          /**< It stands in for another device. */
            host_debuggable,                   /**< A debugger of the host stops in its kernels. */
            fp16,                              /**< Kernels may use `half`. */
            fp64,                              /**< Kernels may use `double`. */
            atomic64,                          /**< Kernels may use 64-bit atomics. */
            image,                             /**< It has images. */
            online_compiler,                   /**< It compiles kernels while the program runs. */
            online_linker,                     /**< It links kernels while the program runs. */
            queue_profiling,                   /**< Its queues can time their commands. */
            usm_device_allocations,            /**< It has device USM. */
            usm_host_allocations,              /**< It has host USM. */
            usm_atomic_host_allocations,       /**< Host USM takes atomics from both sides. */
            usm_shared_allocations,            /**< It has shared USM. */
            usm_atomic_shared_allocations,     /**< Shared USM takes atomics from both sides. */
            usm_system_allocations,            /**< It reaches memory of the system allocator. */
            ext_intel_pci_address,             /**< It tells its place on the PCI bus. */
            ext_intel_gpu_eu_simd_width,       /**< It tells the width of its units. */
            ext_intel_gpu_eu_count,            /**< It counts its execution units. */
            ext_intel_gpu_slices,              /**< It counts its slices. */
            ext_intel_gpu_subslices_per_slice, /**< It counts a slice's subslices. */
            ext_intel_gpu_eu_count_per_subslice,  /**< It counts a subslice's units. */
            ext_intel_gpu_hw_threads_per_eu,      /**< It counts a unit's threads. */
            ext_intel_max_mem_bandwidth,          /**< It tells the bandwidth of its memory. */
            ext_intel_device_info_uuid,           /**< It tells its UUID. */
            ext_intel_free_memory,                /**< It tells how much memory is free. */
            ext_intel_device_id,                  /**< It tells the number of its model. */
            ext_intel_memory_clock_rate,          /**< It tells the clock of its memory. */
            ext_intel_memory_bus_width,           /**< It tells the bus of its memory. */
            ext_oneapi_external_memory_import,    /**< It takes memory of Vulkan. */
            ext_oneapi_external_semaphore_import, /**< It takes semaphores of Vulkan. */
            ext_oneapi_graph,                     /**< Its graphs take other commands later. */
            ext_oneapi_limited_graph,             /**< It launches graphs. */
        };
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Holds the question the library answers for each aspect, in their order.
    inline constexpr const char* K_ASPECT_QUERIES[] = {
        "aspect::cpu",
        "aspect::gpu",
        "aspect::accelerator",
        "aspect::custom",
        "aspect::emulated",
        "aspect::host_debuggable",
        "aspect::fp16",
        "aspect::fp64",
        "aspect::atomic64",
        "aspect::image",
        "aspect::online_compiler",
        "aspect::online_linker",
        "aspect::queue_profiling",
        "aspect::usm_device_allocations",
        "aspect::usm_host_allocations",
        "aspect::usm_atomic_host_allocations",
        "aspect::usm_shared_allocations",
        "aspect::usm_atomic_shared_allocations",
        "aspect::usm_system_allocations",
        "aspect::ext_intel_pci_address",
        "aspect::ext_intel_gpu_eu_simd_width",
        "aspect::ext_intel_gpu_eu_count",
        "aspect::ext_intel_gpu_slices",
        "aspect::ext_intel_gpu_subslices_per_slice",
        "aspect::ext_intel_gpu_eu_count_per_subslice",
        "aspect::ext_intel_gpu_hw_threads_per_eu",
        "aspect::ext_intel_max_mem_bandwidth",
        "aspect::ext_intel_device_info_uuid",
        "aspect::ext_intel_free_memory",
        "aspect::ext_intel_device_id",
        "aspect::ext_intel_memory_clock_rate",
        "aspect::ext_intel_memory_bus_width",
        "aspect::ext_oneapi_external_memory_import",
        "aspect::ext_oneapi_external_semaphore_import",
        "aspect::ext_oneapi_graph",
        "aspect::ext_oneapi_limited_graph",
    };

    /// @brief Counts the aspects.
    inline constexpr std::size_t K_ASPECT_COUNT =
        sizeof(K_ASPECT_QUERIES) / sizeof(K_ASPECT_QUERIES[0]);

    static_assert(K_ASPECT_COUNT ==
                      static_cast<std::size_t>(sycl::aspect::ext_oneapi_limited_graph) + 1,
                  "Every aspect has its question.");
} // namespace SushiSYCL::Api
