/**************************************************************************/
/* host_kernel.hpp                                                        */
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
 * @file host_kernel.hpp
 * @brief Declares how the host backend calls a kernel compiled into the consumer's binary.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <SushiSYCL/target_host/range_chunk.hpp>

namespace SushiSYCL::TargetHost
{
    /// @brief Runs the kernel object @p argument points to over the items of @p chunk.
    using RangeInvoker = void (*)(const void* argument, const RangeChunk& chunk);

    /**
     * @brief Holds the functions of one kernel type; its address is the kernel's handle on the host.
     *
     * The host pass instantiates one per kernel, and it lives as long as the binary that holds it.
     */
    struct HostKernel
    {
            RangeInvoker run_range; /**< Runs a part of a range kernel; null without one. */
    };

    /// @brief Calls the kernel object @p argument points to with the indices of each item.
    /// @tparam Kernel A type called with three `std::uint64_t`, the slowest dimension first.
    template <typename Kernel>
    void run_range_chunk(const void* argument, const RangeChunk& chunk)
    {
        visit_chunk(chunk, *static_cast<const Kernel*>(argument));
    }

    /// @brief Holds the table of the range kernel @p Kernel, as `run_range_chunk` calls it.
    template <typename Kernel>
    inline constexpr HostKernel K_RANGE_KERNEL{&run_range_chunk<Kernel>};
} // namespace SushiSYCL::TargetHost
