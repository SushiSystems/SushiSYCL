/**************************************************************************/
/* kernel_facts.hpp                                                       */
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
 * @file kernel_facts.hpp
 * @brief Declares what a device tells about one kernel.
 * @author Mustafa Garip
 * @see modules/runtime/kernel_slots/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL::Runtime
{
    /// @brief Holds how a kernel runs on a device; a 0 says that the device's own answer holds.
    struct KernelFacts
    {
            std::uint64_t largest_group = 0;     /**< Limits the work-items of a group. */
            std::uint64_t group_multiple = 0;    /**< Divides the sizes of groups that run best. */
            std::uint64_t largest_sub_group = 0; /**< Limits the work-items of a sub-group. */
            std::uint64_t private_bytes = 0; /**< Counts the bytes a work-item keeps in memory. */
    };
} // namespace SushiSYCL::Runtime
