/**************************************************************************/
/* compile_vec_aliases.cpp                                                */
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
 * @file compile_vec_aliases.cpp
 * @brief Checks the short names of the vectors.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/vec_aliases.hpp>

#include <cstdint>
#include <type_traits>

namespace VecAliasesChecks
{
    using sycl::vec;

    static_assert(std::is_same_v<sycl::char2, vec<std::int8_t, 2>>);
    static_assert(std::is_same_v<sycl::uchar3, vec<std::uint8_t, 3>>);
    static_assert(std::is_same_v<sycl::short4, vec<std::int16_t, 4>>);
    static_assert(std::is_same_v<sycl::ushort8, vec<std::uint16_t, 8>>);
    static_assert(std::is_same_v<sycl::int16, vec<std::int32_t, 16>>);
    static_assert(std::is_same_v<sycl::uint2, vec<std::uint32_t, 2>>);
    static_assert(std::is_same_v<sycl::long3, vec<std::int64_t, 3>>);
    static_assert(std::is_same_v<sycl::ulong4, vec<std::uint64_t, 4>>);
    static_assert(std::is_same_v<sycl::half8, vec<sycl::half, 8>>);
    static_assert(std::is_same_v<sycl::float16, vec<float, 16>>);
    static_assert(std::is_same_v<sycl::double2, vec<double, 2>>);

    static_assert(std::is_same_v<sycl::float2, vec<float, 2>>);
    static_assert(std::is_same_v<sycl::float3, vec<float, 3>>);
    static_assert(std::is_same_v<sycl::float4, vec<float, 4>>);
    static_assert(std::is_same_v<sycl::float8, vec<float, 8>>);
} // namespace VecAliasesChecks
