/**************************************************************************/
/* kernel_slot_of.hpp                                                     */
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
 * @file kernel_slot_of.hpp
 * @brief Declares the slot each kernel has in the binary that launches it.
 * @author Mustafa Garip
 * @see modules/direct/kernel_entry/README.md
 */

#pragma once

#include <SushiSYCL/kernel_entry/front_end.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>
#include <SushiSYCL/target_host/host_kernel.hpp>

#if SUSHISYCL_COMPILES_KERNELS
namespace SushiSYCL
{
    /// @brief Names this binary by its address; every binary has one of its own.
    [[gnu::visibility("hidden")]] inline constexpr char K_BINARY_ANCHOR = 0;

#if defined(__SUSHISYCL_HOST_TARGET__)
    /// @brief Returns the host's code of the kernel whose object is an @p Argument, compiled for the
    /// one way it is launched.
    template <typename Argument>
    [[nodiscard]] constexpr const TargetHost::HostKernel* host_kernel_of() noexcept
    {
        if constexpr (Argument::K_HAS_WORK_GROUPS)
        {
            return &TargetHost::K_GROUP_KERNEL<Argument>;
        }
        else
        {
            return &TargetHost::K_RANGE_KERNEL<Argument>;
        }
    }
#else
    /// @brief Returns null, since this source is not compiled for the host.
    template <typename Argument>
    [[nodiscard]] constexpr const TargetHost::HostKernel* host_kernel_of() noexcept
    {
        return nullptr;
    }
#endif

    /// @brief Holds the slot of the kernel @p Name, whose object is an @p Argument.
    template <typename Name, typename Argument>
    [[gnu::visibility("hidden")]] inline Runtime::KernelSlot kernel_slot_of{
        __builtin_sycl_unique_stable_name(Name), &K_BINARY_ANCHOR, host_kernel_of<Argument>(), {}};
} // namespace SushiSYCL
#endif
