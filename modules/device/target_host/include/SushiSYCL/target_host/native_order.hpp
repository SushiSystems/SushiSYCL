/**************************************************************************/
/* native_order.hpp                                                       */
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
 * @file native_order.hpp
 * @brief Declares the numbers the compiler gives the orders of memory accesses.
 * @author Mustafa Garip
 * @see modules/device/target_host/README.md
 */

#pragma once

#include <SushiSYCL/target_contract/memory_order.hpp>

namespace SushiSYCL::TargetHost
{
    /// @brief Returns the number the compiler's atomic operations take for @p order.
    [[nodiscard]] constexpr int native_order(MemoryOrder order) noexcept
    {
        switch (order)
        {
            case MemoryOrder::Relaxed: return __ATOMIC_RELAXED;
            case MemoryOrder::Acquire: return __ATOMIC_ACQUIRE;
            case MemoryOrder::Release: return __ATOMIC_RELEASE;
            case MemoryOrder::AcquireRelease: return __ATOMIC_ACQ_REL;
            case MemoryOrder::Sequential: break;
        }
        return __ATOMIC_SEQ_CST;
    }
} // namespace SushiSYCL::TargetHost
