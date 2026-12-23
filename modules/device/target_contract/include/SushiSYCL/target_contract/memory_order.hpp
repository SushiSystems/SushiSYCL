/**************************************************************************/
/* memory_order.hpp                                                       */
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
 * @file memory_order.hpp
 * @brief Declares how an operation orders the memory accesses around it, and for whom.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <cstdint>

namespace SushiSYCL
{
    /// @brief Says which accesses may not move across an operation, as C++ names the orders.
    enum class MemoryOrder : std::uint32_t
    {
        Relaxed,        /**< None is held back. */
        Acquire,        /**< None behind it moves before it. */
        Release,        /**< None before it moves behind it. */
        AcquireRelease, /**< Both of the above. */
        Sequential,     /**< Both, in one order all threads agree on. */
    };

    /// @brief Says which work-items see the accesses in that order.
    enum class MemoryScope : std::uint32_t
    {
        WorkItem,  /**< The calling one. */
        SubGroup,  /**< Those of its sub-group. */
        WorkGroup, /**< Those of its work-group. */
        Device,    /**< Those of its device. */
        System,    /**< Those of all devices and the threads of the host. */
    };
} // namespace SushiSYCL
