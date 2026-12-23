/**************************************************************************/
/* compile_element_traits.cpp                                             */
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
 * @file compile_element_traits.cpp
 * @brief Checks what the headers know about each kind of group.
 * @author Mustafa Garip
 * @see tests/api/vector_types/README.md
 */

#include <SushiSYCL/vector_types/element_traits.hpp>

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/vector_types/half.hpp>
#include <SushiSYCL/vector_types/marray.hpp>
#include <SushiSYCL/vector_types/vec.hpp>

namespace ElementTraitsChecks
{
    using SushiSYCL::Api::ElementNeed;
    using SushiSYCL::Api::ElementTraits;
    using SushiSYCL::Api::GroupElement;
    using SushiSYCL::Api::GroupOf;
    using SushiSYCL::Api::is_group_v;
    using SushiSYCL::Api::is_operand_v;
    using SushiSYCL::Api::is_writable_view_v;
    using SushiSYCL::Api::Swizzle;
    using sycl::marray;
    using sycl::vec;

    static_assert(is_group_v<vec<int, 4>> && is_group_v<const marray<float, 5>>);
    static_assert(is_group_v<Swizzle<const int, 2, 0>>);
    static_assert(!is_group_v<int> && !is_group_v<int[4]>);

    static_assert(std::is_same_v<GroupOf<Swizzle<const float, 3, 1>>, vec<float, 2>>);
    static_assert(std::is_same_v<GroupElement<Swizzle<const float, 3, 1>>, float>);
    static_assert(ElementTraits<marray<char, 7>>::K_COUNT == 7);

    static_assert(std::is_same_v<ElementTraits<vec<double, 3>>::Truth, vec<std::int64_t, 3>>);
    static_assert(std::is_same_v<ElementTraits<vec<sycl::half, 2>>::Truth, vec<std::int16_t, 2>>);
    static_assert(std::is_same_v<ElementTraits<marray<double, 3>>::Truth, marray<bool, 3>>);

    static_assert(ElementTraits<vec<sycl::half, 2>>::offers(ElementNeed::Number));
    static_assert(!ElementTraits<vec<float, 2>>::offers(ElementNeed::Bits));
    static_assert(ElementTraits<vec<std::byte, 2>>::offers(ElementNeed::Bits));
    static_assert(!ElementTraits<vec<std::byte, 2>>::offers(ElementNeed::Number));
    static_assert(!ElementTraits<vec<std::byte, 2>>::offers(ElementNeed::Integer));
    static_assert(!ElementTraits<marray<float, 2>>::offers(ElementNeed::Integer));

    static_assert(is_writable_view_v<Swizzle<int, 2, 0>>);
    static_assert(!is_writable_view_v<Swizzle<int, 2, 2>>);
    static_assert(!is_writable_view_v<Swizzle<const int, 2, 0>>);
    static_assert(!is_writable_view_v<vec<int, 2>>);

    static_assert(is_operand_v<vec<float, 2>, int>);
    static_assert(is_operand_v<vec<float, 2>, Swizzle<const float, 0, 0>>);
    static_assert(!is_operand_v<vec<float, 2>, vec<float, 3>>);
    static_assert(!is_operand_v<vec<float, 2>, vec<int, 2>>);
} // namespace ElementTraitsChecks
