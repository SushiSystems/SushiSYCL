/**************************************************************************/
/* matrix_product_queries.hpp                                             */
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
 * @file matrix_product_queries.hpp
 * @brief Declares the question which products of matrices a device's sub-groups compute.
 * @author Mustafa Garip
 * @see modules/runtime/matrix_products/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks how many rows and columns the 16-bit fragments have which a sub-group multiplies
    /// into `float`, or 0 for a device without such a product.
    inline constexpr DeviceQuery<std::uint64_t> K_HALF_PRODUCT_EDGE{"half_product_edge"};
} // namespace SushiSYCL::Runtime
