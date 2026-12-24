/**************************************************************************/
/* core_aspects.hpp                                                       */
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
 * @file core_aspects.hpp
 * @brief Declares the keys of the SYCL 2020 aspects a device answers itself.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks whether the device is the CPU of the host.
    inline constexpr DeviceQuery<bool> K_ASPECT_CPU{"aspect::cpu"};

    /// @brief Asks whether the device is a graphics processor.
    inline constexpr DeviceQuery<bool> K_ASPECT_GPU{"aspect::gpu"};

    /// @brief Asks whether the device is another processor made to compute.
    inline constexpr DeviceQuery<bool> K_ASPECT_ACCELERATOR{"aspect::accelerator"};

    /// @brief Asks whether kernels may use 16-bit floating point.
    inline constexpr DeviceQuery<bool> K_ASPECT_FP16{"aspect::fp16"};

    /// @brief Asks whether kernels may use 64-bit floating point.
    inline constexpr DeviceQuery<bool> K_ASPECT_FP64{"aspect::fp64"};

    /// @brief Asks whether kernels may use 64-bit atomic operations.
    inline constexpr DeviceQuery<bool> K_ASPECT_ATOMIC64{"aspect::atomic64"};

    /// @brief Asks whether a queue can time its commands.
    inline constexpr DeviceQuery<bool> K_ASPECT_QUEUE_PROFILING{"aspect::queue_profiling"};

    /// @brief Asks whether there is device USM.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_DEVICE{"aspect::usm_device_allocations"};

    /// @brief Asks whether there is host USM.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_HOST{"aspect::usm_host_allocations"};

    /// @brief Asks whether host and device may update host USM atomically at once.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_ATOMIC_HOST{
        "aspect::usm_atomic_host_allocations"};

    /// @brief Asks whether there is shared USM.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_SHARED{"aspect::usm_shared_allocations"};

    /// @brief Asks whether host and device may update shared USM atomically at once.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_ATOMIC_SHARED{
        "aspect::usm_atomic_shared_allocations"};

    /// @brief Asks whether kernels may use memory of the system allocator.
    inline constexpr DeviceQuery<bool> K_ASPECT_USM_SYSTEM{"aspect::usm_system_allocations"};

    /// @brief Asks whether graphs run on the device and take other commands later.
    inline constexpr DeviceQuery<bool> K_ASPECT_GRAPH{"aspect::ext_oneapi_graph"};

    /// @brief Asks whether graphs run on the device.
    inline constexpr DeviceQuery<bool> K_ASPECT_LIMITED_GRAPH{"aspect::ext_oneapi_limited_graph"};
} // namespace SushiSYCL::Runtime
