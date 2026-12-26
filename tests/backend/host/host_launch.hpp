/**************************************************************************/
/* host_launch.hpp                                                        */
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
 * @file host_launch.hpp
 * @brief Defines how a test opens the host device and launches a callable on it.
 * @author Mustafa Garip
 * @see tests/backend/host/README.md
 */

#pragma once

#include <array>
#include <cstdint>
#include <memory>
#include <utility>

#include <SushiSYCL/backend_interface/context.hpp>
#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/cpu_info/cpu_info.hpp>
#include <SushiSYCL/host/host_backend.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

/// @brief Counts the bytes of memory of the CPU below: 1 GiB.
inline constexpr std::uint64_t K_TEST_MEMORY = std::uint64_t{1} << 30;

/// @brief Holds the size of the cache such a machine has.
inline constexpr std::uint64_t K_TEST_CACHE = std::uint64_t{32} << 20;

/// @brief Holds the range of a kernel that runs once.
inline constexpr std::array<std::uint64_t, 3> K_ONE_ITEM{1, 1, 1};

/// @brief Describes a CPU with @p threads hardware threads.
inline SushiSYCL::CpuInfo test_cpu(std::uint32_t threads)
{
    return {"Test CPU", "AuthenticAMD", "x86_64", threads, K_TEST_MEMORY, K_TEST_CACHE, 64,
            4700, 32};
}

/// @brief Returns an open context of a host device with @p threads workers.
inline std::unique_ptr<SushiSYCL::Runtime::Context> open_host(std::uint32_t threads)
{
    SushiSYCL::HostBackend::HostBackend backend(test_cpu(threads));
    return backend.find_platforms().at(0).devices.at(0)->open_context().value();
}

/// @brief Returns the launch of @p kernel over @p range; the kernel outlives the launch's use.
template <typename Kernel>
SushiSYCL::Runtime::KernelLaunch launch_of(const Kernel& kernel, std::array<std::uint64_t, 3> range)
{
    SushiSYCL::Runtime::KernelLaunch launch;
    launch.kernel = &SushiSYCL::TargetHost::K_RANGE_KERNEL<Kernel>;
    launch.argument = &kernel;
    launch.argument_size = sizeof(Kernel);
    launch.argument_alignment = alignof(Kernel);
    launch.global_range = range;
    return launch;
}

/// @brief Returns the launch of @p kernel over @p range in groups of @p local work-items; the kernel
/// takes a `WorkItemPlace` and outlives the launch's use.
template <typename Kernel>
SushiSYCL::Runtime::KernelLaunch launch_of(const Kernel& kernel, std::array<std::uint64_t, 3> range,
                                           std::array<std::uint64_t, 3> local)
{
    SushiSYCL::Runtime::KernelLaunch launch;
    launch.kernel = &SushiSYCL::TargetHost::K_GROUP_KERNEL<Kernel>;
    launch.argument = &kernel;
    launch.argument_size = sizeof(Kernel);
    launch.argument_alignment = alignof(Kernel);
    launch.global_range = range;
    launch.local_range = local;
    return launch;
}
