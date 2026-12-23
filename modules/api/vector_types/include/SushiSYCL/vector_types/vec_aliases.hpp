/**************************************************************************/
/* vec_aliases.hpp                                                        */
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
 * @file vec_aliases.hpp
 * @brief Declares the short names of vectors, such as `float4`.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Names the vectors of 2, 3, 4, 8 and 16 elements of @p type after @p name.
#define SUSHISYCL_ALIASES(name, type)                                                              \
    using name##2 = vec<type, 2>;                                                                  \
    using name##3 = vec<type, 3>;                                                                  \
    using name##4 = vec<type, 4>;                                                                  \
    using name##8 = vec<type, 8>;                                                                  \
    using name##16 = vec<type, 16>;

        SUSHISYCL_ALIASES(char, std::int8_t)
        SUSHISYCL_ALIASES(uchar, std::uint8_t)
        SUSHISYCL_ALIASES(short, std::int16_t)
        SUSHISYCL_ALIASES(ushort, std::uint16_t)
        SUSHISYCL_ALIASES(int, std::int32_t)
        SUSHISYCL_ALIASES(uint, std::uint32_t)
        SUSHISYCL_ALIASES(long, std::int64_t)
        SUSHISYCL_ALIASES(ulong, std::uint64_t)
        SUSHISYCL_ALIASES(half, half)
        SUSHISYCL_ALIASES(float, float)
        SUSHISYCL_ALIASES(double, double)

#undef SUSHISYCL_ALIASES
    } // namespace sushisycl_v0
} // namespace sycl
