/**************************************************************************/
/* vector_queries.hpp                                                     */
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
 * @file vector_queries.hpp
 * @brief Declares the keys of the questions about the width of a device's vectors.
 * @author Mustafa Garip
 * @see modules/runtime/device_info/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/device_info/device_query.hpp>

namespace SushiSYCL::Runtime
{
    /// @brief Asks how many `char`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_CHAR_VECTOR_WIDTH{"vector_width_char"};

    /// @brief Asks how many `short`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_SHORT_VECTOR_WIDTH{"vector_width_short"};

    /// @brief Asks how many `int`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_INT_VECTOR_WIDTH{"vector_width_int"};

    /// @brief Asks how many `long`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_LONG_VECTOR_WIDTH{"vector_width_long"};

    /// @brief Asks how many `long long`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_LONG_LONG_VECTOR_WIDTH{"vector_width_long_long"};

    /// @brief Asks how many `float`s one instruction of a work-item computes with.
    inline constexpr DeviceQuery<std::uint64_t> K_FLOAT_VECTOR_WIDTH{"vector_width_float"};

    /// @brief Asks how many `double`s one instruction of a work-item computes with; 0 without
    /// `fp64`.
    inline constexpr DeviceQuery<std::uint64_t> K_DOUBLE_VECTOR_WIDTH{"vector_width_double"};

    /// @brief Asks how many `half`s one instruction of a work-item computes with; 0 without
    /// `fp16`.
    inline constexpr DeviceQuery<std::uint64_t> K_HALF_VECTOR_WIDTH{"vector_width_half"};
} // namespace SushiSYCL::Runtime
