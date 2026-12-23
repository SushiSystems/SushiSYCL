/**************************************************************************/
/* memory_scope.hpp                                                       */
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
 * @file memory_scope.hpp
 * @brief Declares the memory scopes of SYCL.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/target_contract/memory_order.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Says which work-items an order of memory accesses holds for.
        enum class memory_scope : std::uint32_t
        {
            work_item = static_cast<std::uint32_t>(
                SushiSYCL::MemoryScope::WorkItem), /**< The calling one. */
            sub_group = static_cast<std::uint32_t>(
                SushiSYCL::MemoryScope::SubGroup), /**< Those of its sub-group. */
            work_group = static_cast<std::uint32_t>(
                SushiSYCL::MemoryScope::WorkGroup), /**< Those of its work-group. */
            device = static_cast<std::uint32_t>(
                SushiSYCL::MemoryScope::Device), /**< Those of its device. */
            system = static_cast<std::uint32_t>(
                SushiSYCL::MemoryScope::System), /**< Those of all devices and the host. */
        };

        inline constexpr memory_scope memory_scope_work_item = memory_scope::work_item;
        inline constexpr memory_scope memory_scope_sub_group = memory_scope::sub_group;
        inline constexpr memory_scope memory_scope_work_group = memory_scope::work_group;
        inline constexpr memory_scope memory_scope_device = memory_scope::device;
        inline constexpr memory_scope memory_scope_system = memory_scope::system;
    } // namespace sushisycl_v0
} // namespace sycl
