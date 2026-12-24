/**************************************************************************/
/* kernel_access.hpp                                                      */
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
 * @file kernel_access.hpp
 * @brief Declares the functions of the library behind kernels and their bundles.
 * @author Mustafa Garip
 * @see modules/api/kernel_bundles/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>

#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/devices/device_access.hpp>
#include <SushiSYCL/kernel_slots/kernel_facts.hpp>
#include <SushiSYCL/kernel_slots/named_kernel.hpp>
#include <SushiSYCL/status/status.hpp>
#include <SushiSYCL/version/export.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names a kernel as long as the binary that launches it is loaded.
    using KernelReference = const Runtime::NamedKernel*;

    /// @brief Holds the room a caller has for a list of kernels.
    struct KernelRoom
    {
            KernelReference* kernels = nullptr; /**< Points to the room. */
            std::size_t capacity = 0;           /**< Counts its kernels. */
    };

    /// @brief Holds the work-groups of a launch.
    struct GroupShape
    {
            WorkSize size;               /**< Counts the work-items of one. */
            std::size_t local_bytes = 0; /**< Counts the bytes of its dynamic local memory. */
    };

    /// @brief Finds the kernel named by the type @p type_name, one of the source @p source before
    /// others, or returns `Status::Unsupported`.
    [[nodiscard]] SUSHISYCL_API Status find_kernel(const char* type_name, const void* source,
                                                   KernelReference& kernel) noexcept;

    /// @brief Lists the kernels of the program.
    /// @param count Gets their number, of which as many are written as there is room for.
    [[nodiscard]] SUSHISYCL_API Status list_kernels(KernelRoom room, std::size_t& count) noexcept;

    /// @brief Makes @p kernel ready to run on @p device, or returns `Status::Unsupported` when it was
    /// not compiled for it.
    [[nodiscard]] SUSHISYCL_API Status load_kernel(KernelReference kernel,
                                                   DeviceHandle device) noexcept;

    /// @brief Finds how @p kernel runs on @p device; every fact is filled.
    [[nodiscard]] SUSHISYCL_API Status describe_kernel(KernelReference kernel, DeviceHandle device,
                                                       Runtime::KernelFacts& facts) noexcept;

    /// @brief Finds how many work-groups like @p group of @p kernel run at once on @p device, which
    /// is none when it cannot run them.
    [[nodiscard]] SUSHISYCL_API Status count_groups_at_once(KernelReference kernel,
                                                            DeviceHandle device,
                                                            const GroupShape& group,
                                                            std::uint64_t& count) noexcept;
} // namespace SushiSYCL::Api
