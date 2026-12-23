/**************************************************************************/
/* compile_vector_members.cpp                                             */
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
 * @file compile_vector_members.cpp
 * @brief Checks the members a vector and its views share.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/vector_members.hpp>

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/vector_types/vec.hpp>

namespace VectorMembersChecks
{
    using sycl::vec;

    constexpr vec<float, 3> K_NUMBERS(1.5F, -2.5F, 3.0F);

    static_assert(vec<float, 3>::size() == 3 && vec<float, 3>::byte_size() == 16);
    static_assert(vec<char, 1>::byte_size() == 1 && vec<double, 16>::byte_size() == 128);
    static_assert(std::is_same_v<vec<float, 3>::value_type, float>);
    static_assert(std::is_same_v<vec<float, 3>::element_type, float>);

    static_assert(std::is_same_v<decltype(K_NUMBERS.convert<int>()), vec<int, 3>>);
    static_assert(K_NUMBERS.convert<double>()[1] == -2.5);
    static_assert(vec<int, 2>(3, 300).convert<unsigned char>()[1] == 44);

    static_assert(vec<float, 2>(1.0F, -1.0F).as<vec<std::uint32_t, 2>>()[1] == 0xBF800000U);
    static_assert(vec<std::uint8_t, 4>(1, 2, 3, 4).as<vec<std::uint32_t, 1>>()[0] == 0x04030201U);
    static_assert(K_NUMBERS.swizzle<2, 0>().as<vec<std::int32_t, 2>>()[0] == 0x40400000);

    /// @brief Writes a vector and a view past the numbers they skip.
    constexpr bool stores()
    {
        float written[6] = {};
        K_NUMBERS.store(1, written);
        K_NUMBERS.swizzle<2>().store(0, written);
        return written[0] == 3.0F && written[1] == 0 && written[3] == 1.5F && written[5] == 3.0F;
    }
    static_assert(stores());

#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    static_assert(K_NUMBERS.get_count() == 3 && K_NUMBERS.get_size() == 16);
#pragma clang diagnostic pop
} // namespace VectorMembersChecks
