/**************************************************************************/
/* local_memory.hpp                                                       */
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
 * @file local_memory.hpp
 * @brief Declares memory that the work-items of a group share.
 * @author Mustafa Garip
 * @see modules/direct/work_groups/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/current_target/current_target.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL
{
    /**
     * @brief Returns an object in the local memory of the group; its value is not set.
     *
     * Every call gives an object of its own, and all work-items of the group get the same one.
     *
     * @tparam Object A type that needs neither a constructor nor a destructor, such as `float[16]`.
     * @pre Every work-item of the group makes the same calls in the same order.
     */
    template <typename Object>
    [[nodiscard, gnu::always_inline]] inline Object& local_memory(WorkGroup)
    {
        static_assert(std::is_trivially_default_constructible_v<Object> &&
                          std::is_trivially_destructible_v<Object>,
                      "Local memory holds objects without a constructor or a destructor.");
        return *static_cast<Object*>(
            CurrentTarget::template static_local<sizeof(Object), alignof(Object)>());
    }
} // namespace SushiSYCL
