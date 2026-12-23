/**************************************************************************/
/* compile_marray_aliases.cpp                                             */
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
 * @file compile_marray_aliases.cpp
 * @brief Checks the short names of the math arrays.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/marray_aliases.hpp>

#include <cstdint>
#include <type_traits>

namespace MarrayAliasesChecks
{
    using sycl::marray;

    static_assert(std::is_same_v<sycl::mchar2, marray<std::int8_t, 2>>);
    static_assert(std::is_same_v<sycl::muchar3, marray<std::uint8_t, 3>>);
    static_assert(std::is_same_v<sycl::mshort4, marray<std::int16_t, 4>>);
    static_assert(std::is_same_v<sycl::mushort8, marray<std::uint16_t, 8>>);
    static_assert(std::is_same_v<sycl::mint16, marray<std::int32_t, 16>>);
    static_assert(std::is_same_v<sycl::muint2, marray<std::uint32_t, 2>>);
    static_assert(std::is_same_v<sycl::mlong3, marray<std::int64_t, 3>>);
    static_assert(std::is_same_v<sycl::mulong4, marray<std::uint64_t, 4>>);
    static_assert(std::is_same_v<sycl::mhalf8, marray<sycl::half, 8>>);
    static_assert(std::is_same_v<sycl::mfloat16, marray<float, 16>>);
    static_assert(std::is_same_v<sycl::mdouble2, marray<double, 2>>);
} // namespace MarrayAliasesChecks
