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
 * @brief Declares the memory orders of SYCL.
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
        /// @brief Says which accesses may not move across an operation.
        enum class memory_order : std::uint32_t
        {
            relaxed = static_cast<std::uint32_t>(
                SushiSYCL::MemoryOrder::Relaxed), /**< None is held back. */
            acquire = static_cast<std::uint32_t>(
                SushiSYCL::MemoryOrder::Acquire), /**< None behind it moves before it. */
            release = static_cast<std::uint32_t>(
                SushiSYCL::MemoryOrder::Release), /**< None before it moves behind it. */
            acq_rel = static_cast<std::uint32_t>(
                SushiSYCL::MemoryOrder::AcquireRelease), /**< Both of the above. */
            seq_cst = static_cast<std::uint32_t>(
                SushiSYCL::MemoryOrder::Sequential), /**< Both, in one order for all. */
        };

        inline constexpr memory_order memory_order_relaxed = memory_order::relaxed;
        inline constexpr memory_order memory_order_acquire = memory_order::acquire;
        inline constexpr memory_order memory_order_release = memory_order::release;
        inline constexpr memory_order memory_order_acq_rel = memory_order::acq_rel;
        inline constexpr memory_order memory_order_seq_cst = memory_order::seq_cst;
    } // namespace sushisycl_v0
} // namespace sycl
