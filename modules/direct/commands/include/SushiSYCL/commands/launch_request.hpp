/**************************************************************************/
/* launch_request.hpp                                                     */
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
 * @file launch_request.hpp
 * @brief Declares what a launch hands to the runtime library.
 * @author Mustafa Garip
 * @see modules/direct/commands/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/commands/device_needs.hpp>
#include <SushiSYCL/commands/scratch_request.hpp>
#include <SushiSYCL/commands/work_size.hpp>
#include <SushiSYCL/kernel_slots/kernel_slot.hpp>

namespace SushiSYCL
{
    /// @brief Holds one launch; the kernel object stays with the caller.
    struct LaunchRequest
    {
            Runtime::KernelSlot* kernel = nullptr; /**< Names the kernel. */
            void* argument = nullptr;              /**< Points to the kernel object. */
            std::size_t argument_size = 0;         /**< Counts the bytes of the kernel object. */
            std::size_t argument_alignment = 1;    /**< Aligns the kernel object. */
            WorkSize global_size;                  /**< Counts the work-items. */
            WorkSize local_size{{0, 0, 0}};        /**< Counts the work-items of a group; zeros let
                                                      the backend choose and allow no barrier. */
            std::size_t dynamic_local_size = 0;    /**< Counts a group's bytes of local memory that
                                                      the launch sizes. */
            ScratchRequest scratch;                /**< Asks for memory of the queue. */
            bool runs_together = false;            /**< Asks that all groups run at once. */
            const DeviceNeeds* device_needs = nullptr; /**< Says what the device must have; null for
                                                          nothing. */
    };
} // namespace SushiSYCL
