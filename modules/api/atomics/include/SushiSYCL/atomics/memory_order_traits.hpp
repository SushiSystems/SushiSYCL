/**************************************************************************/
/* memory_order_traits.hpp                                                */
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
 * @file memory_order_traits.hpp
 * @brief Declares the orders of the reads and writes that go with an order of both.
 * @author Mustafa Garip
 * @see modules/api/atomics/README.md
 */

#pragma once

#include <SushiSYCL/atomics/memory_order.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Holds the orders a read and a write take beside an operation that does both.
        /// @tparam ReadModifyWriteOrder `relaxed`, `acq_rel` or `seq_cst`.
        template <memory_order ReadModifyWriteOrder>
        struct memory_order_traits
        {
                static_assert(ReadModifyWriteOrder == memory_order::relaxed ||
                                  ReadModifyWriteOrder == memory_order::acq_rel ||
                                  ReadModifyWriteOrder == memory_order::seq_cst,
                              "An atomic_ref is relaxed, acq_rel or seq_cst.");

                static constexpr memory_order read_order =
                    ReadModifyWriteOrder == memory_order::acq_rel ? memory_order::acquire
                                                                  : ReadModifyWriteOrder;
                static constexpr memory_order write_order =
                    ReadModifyWriteOrder == memory_order::acq_rel ? memory_order::release
                                                                  : ReadModifyWriteOrder;
        };
    } // namespace sushisycl_v0
} // namespace sycl
