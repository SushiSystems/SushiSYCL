/**************************************************************************/
/* kernel_slot.hpp                                                        */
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
 * @file kernel_slot.hpp
 * @brief Declares the record a binary keeps for each of its kernels.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_slots/README.md
 */

#pragma once

#include <cstddef>

namespace SushiSYCL::TargetHost
{
    struct HostKernel;
} // namespace SushiSYCL::TargetHost

namespace SushiSYCL::Runtime
{
    /**
     * @brief Names one kernel of one source and keeps the handles the runtime found for it.
     *
     * The binary fills everything but the handles, which belong to the runtime library alone.
     */
    struct KernelSlot
    {
            /// @brief Counts the devices whose handles a slot keeps.
            static constexpr std::size_t K_DEVICES = 16;

            const char* name = nullptr;   /**< Holds the symbol of the kernel's entry point. */
            const void* source = nullptr; /**< Names the source by an address in its object. */
            const TargetHost::HostKernel* host_kernel =
                nullptr; /**< Runs the kernel on the host; null when it was not compiled for it. */
            const void* handles[K_DEVICES] = {}; /**< Holds one handle per position in the runtime's
                                                    list of devices; null until it is found. */
    };
} // namespace SushiSYCL::Runtime
