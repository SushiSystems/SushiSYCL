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

#include <SushiSYCL/target_host/group_context.hpp>
#include <SushiSYCL/target_host/group_items.hpp>
#include <SushiSYCL/target_host/range_chunk.hpp>

namespace SushiSYCL::TargetHost
{
    /// @brief Runs the kernel object @p argument points to over the items of @p chunk.
    using RangeInvoker = void (*)(const void* argument, const RangeChunk& chunk);

    /// @brief Runs the kernel object @p argument points to for the next work-items of @p context, as
    /// `visit_group_items` walks them.
    using GroupInvoker = void (*)(const void* argument, GroupContext& context);

    /**
     * @brief Holds the functions of one kernel type; its address is the kernel's handle on the host.
     *
     * One of the two is set. The host pass instantiates one table per kernel, and it lives as long as
     * the binary that holds it.
     */
    struct HostKernel
    {
            RangeInvoker run_range; /**< Runs a part of a kernel over a range; null without one. */
            GroupInvoker run_group; /**< Runs a part of a work-group; null without one. */
    };

    /// @brief Calls the kernel object @p argument points to with the indices of each item.
    /// @tparam Kernel A type called with three `std::uint64_t`, the slowest dimension first.
    template <typename Kernel>
    void run_range_chunk(const void* argument, const RangeChunk& chunk)
    {
        visit_chunk(chunk, *static_cast<const Kernel*>(argument));
    }

    /// @brief Calls the kernel object @p argument points to with the places of the next work-items.
    /// @tparam Kernel A type called with a `WorkItemPlace`.
    template <typename Kernel>
    void run_group_items(const void* argument, GroupContext& context)
    {
        running_group = &context;
        visit_group_items(context, *static_cast<const Kernel*>(argument));
    }

    /// @brief Holds the table of the kernel @p Kernel over a range.
    template <typename Kernel>
    inline constexpr HostKernel K_RANGE_KERNEL{&run_range_chunk<Kernel>, nullptr};

    /// @brief Holds the table of the kernel @p Kernel with work-groups.
    template <typename Kernel>
    inline constexpr HostKernel K_GROUP_KERNEL{nullptr, &run_group_items<Kernel>};
} // namespace SushiSYCL::TargetHost
