/**************************************************************************/
/* atomic_fence.hpp                                                       */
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
 * @file atomic_fence.hpp
 * @brief Declares the memory fence of a work-item.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <SushiSYCL/atomics/memory_order.hpp>
#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Orders the accesses around the call as @p order says, for @p scope.
        inline void atomic_fence(memory_order order, memory_scope scope)
        {
            SushiSYCL::CurrentTarget::fence(static_cast<SushiSYCL::MemoryOrder>(order),
                                            static_cast<SushiSYCL::MemoryScope>(scope));
        }
    } // namespace sushisycl_v0
} // namespace sycl
