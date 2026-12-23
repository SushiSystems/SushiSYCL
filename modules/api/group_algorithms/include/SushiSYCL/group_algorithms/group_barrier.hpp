/**************************************************************************/
/* group_barrier.hpp                                                      */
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
 * @file group_barrier.hpp
 * @brief Declares the barrier of SYCL.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/atomics/memory_scope.hpp>
#include <SushiSYCL/group_algorithms/is_group.hpp>
#include <SushiSYCL/target_contract/memory_order.hpp>
#include <SushiSYCL/work_groups/barrier.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Waits until every work-item of @p group is here; @p scope sees what they wrote.
        template <typename Group, std::enable_if_t<is_group_v<Group>, int> = 0>
        void group_barrier(Group /*group*/, memory_scope scope = Group::fence_scope)
        {
            SushiSYCL::barrier(SushiSYCL::Api::GroupKindOf<Group>(),
                               static_cast<SushiSYCL::MemoryScope>(scope));
        }
    } // namespace sushisycl_v0
} // namespace sycl
