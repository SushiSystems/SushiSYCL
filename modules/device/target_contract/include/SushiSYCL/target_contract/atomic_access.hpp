/**************************************************************************/
/* atomic_access.hpp                                                      */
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
 * @file atomic_access.hpp
 * @brief Declares how an atomic operation reaches memory.
 * @author Mustafa Garip
 * @see modules/device/target_contract/README.md
 */

#pragma once

#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/target_contract/memory_space.hpp>

namespace SushiSYCL
{
    /// @brief Says how one atomic operation relates to the accesses around it.
    struct AtomicAccess
    {
            MemoryOrder order; /**< Says which of them stay on their side of it. */
            MemoryScope scope; /**< Says which work-items see them so. */
            MemorySpace space; /**< Names the memory the object is in. */
    };
} // namespace SushiSYCL
