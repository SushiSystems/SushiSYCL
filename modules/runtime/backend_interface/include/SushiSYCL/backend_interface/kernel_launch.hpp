/**************************************************************************/
/* kernel_launch.hpp                                                      */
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
 * @file kernel_launch.hpp
 * @brief Declares what a stream needs to launch a kernel.
 * @author Mustafa Garip
 * @see modules/runtime/backend_interface/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Names a kernel to the backend that gave the handle; never null in a launch.
    using KernelHandle = const void*;

    /**
     * @brief Holds one launch.
     *
     * The last entry of a range varies fastest. A launch of fewer than three dimensions fills the
     * last entries and holds 1 in the others. A backend is given groups that fit alone.
     */
    struct KernelLaunch
    {
            KernelHandle kernel = nullptr;      /**< Names the kernel. */
            const void* argument = nullptr;     /**< Points to the kernel object. */
            std::size_t argument_size = 0;      /**< Counts the bytes of the kernel object. */
            std::size_t argument_alignment = 1; /**< Aligns the kernel object; a power of two. */
            std::array<std::uint64_t, 3> global_range{1, 1, 1}; /**< Counts the work-items. */
            std::array<std::uint64_t, 3> local_range{};         /**< Counts the work-items of a
                                                                   group; zeros let the backend
                                                                   choose and allow no barrier. */
            std::size_t dynamic_local_size =
                0; /**< Counts a group's bytes of dynamic local memory. */
    };

    /// @brief Returns whether the caller chose the size of the work-groups of @p launch.
    [[nodiscard]] constexpr bool has_work_groups(const KernelLaunch& launch) noexcept
    {
        return launch.local_range[0] != 0 || launch.local_range[1] != 0 ||
               launch.local_range[2] != 0;
    }
} // namespace SushiSYCL::Runtime
