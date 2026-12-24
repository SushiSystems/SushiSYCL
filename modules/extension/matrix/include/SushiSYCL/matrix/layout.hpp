/**************************************************************************/
/* layout.hpp                                                             */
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
 * @file layout.hpp
 * @brief Declares the orders in which a matrix lies in memory.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental::matrix
        {
            /// @brief Names the order of a matrix in memory.
            enum class layout
            {
                row_major = 0,        /**< Row after row. */
                col_major = 1,        /**< Column after column. */
                ext_intel_packed = 2, /**< Rows of small groups, as Intel's matrix units read. */
                dynamic = 3,          /**< Given with each load and store. */
            };
        } // namespace ext::oneapi::experimental::matrix
    } // namespace sushisycl_v0
} // namespace sycl
