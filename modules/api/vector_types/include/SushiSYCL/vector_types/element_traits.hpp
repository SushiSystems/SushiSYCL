/**************************************************************************/
/* element_traits.hpp                                                     */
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
 * @file element_traits.hpp
 * @brief Says which types hold several elements and what an operator gives for them.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <cstddef>
#include <cstdint>
#include <type_traits>

#include <SushiSYCL/device_math/float_format.hpp>
#include <SushiSYCL/device_math/half.hpp>
#include <SushiSYCL/device_math/integer_functions.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <typename DataT, int NumElements>
        class vec;

        template <typename DataT, std::size_t NumElements>
        class marray;
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    template <typename Element, int... Indexes>
    class Swizzle;

    /// @brief Says what an operator asks of the elements.
    enum class ElementNeed : std::uint32_t
    {
        Nothing, /**< Any type. */
        Number,  /**< A type with arithmetic. */
        Integer, /**< An integer. */
        Bits,    /**< An integer or `std::byte`. */
    };

    /// @brief Is the case of a type that is one value.
    template <typename Candidate>
    struct ElementTraits
    {
            using Values = void;
    };

    /// @brief Is the case of a const type.
    template <typename Candidate>
    struct ElementTraits<const Candidate> : ElementTraits<Candidate>
    {
    };

    /// @brief Is the case of a vector: a comparison gives integers in which every bit is set.
    template <typename DataT, int NumElements>
    struct ElementTraits<sycl::vec<DataT, NumElements>>
    {
            using Element = DataT;
            using Index = int;
            using Values = sycl::vec<DataT, NumElements>;
            using Truth = sycl::vec<DeviceMath::IntegerLike<DataT, true>, NumElements>;

            template <typename Other>
            using Rebind = sycl::vec<Other, NumElements>;

            template <Index Count>
            using Resize = sycl::vec<DataT, Count>;

            static constexpr Index K_COUNT = NumElements;
            static constexpr int K_TRUE = -1;

            /// @brief Returns whether the elements offer @p need.
            [[nodiscard]] static constexpr bool offers(ElementNeed need) noexcept
            {
                switch (need)
                {
                    case ElementNeed::Number:
                        return std::is_arithmetic_v<DataT> || DeviceMath::is_float_v<DataT>;
                    case ElementNeed::Integer: return std::is_integral_v<DataT>;
                    case ElementNeed::Bits:
                        return std::is_integral_v<DataT> || std::is_same_v<DataT, std::byte>;
                    default: return true;
                }
            }
    };

    /// @brief Is the case of a view, which is computed with as the vector it shows.
    template <typename Element, int... Indexes>
    struct ElementTraits<Swizzle<Element, Indexes...>>
        : ElementTraits<sycl::vec<std::remove_const_t<Element>, sizeof...(Indexes)>>
    {
    };

    /// @brief Is the case of a math array: a comparison gives `bool`.
    template <typename DataT, std::size_t NumElements>
    struct ElementTraits<sycl::marray<DataT, NumElements>>
    {
            using Element = DataT;
            using Index = std::size_t;
            using Values = sycl::marray<DataT, NumElements>;
            using Truth = sycl::marray<bool, NumElements>;

            template <typename Other>
            using Rebind = sycl::marray<Other, NumElements>;

            template <Index Count>
            using Resize = sycl::marray<DataT, Count>;

            static constexpr Index K_COUNT = NumElements;
            static constexpr int K_TRUE = 1;

            /// @brief Returns whether the elements offer @p need.
            [[nodiscard]] static constexpr bool offers(ElementNeed need) noexcept
            {
                return need == ElementNeed::Nothing || need == ElementNeed::Number ||
                       !DeviceMath::is_float_v<DataT>;
            }
    };

    /// @brief Names the `vec` or `marray` that @p Candidate is or shows, or `void`.
    template <typename Candidate>
    using GroupOf = typename ElementTraits<Candidate>::Values;

    /// @brief Names the type of the elements of @p Group.
    template <typename Group>
    using GroupElement = typename ElementTraits<Group>::Element;

    /// @brief Says whether @p Candidate holds or shows several elements.
    template <typename Candidate>
    inline constexpr bool is_group_v = !std::is_void_v<GroupOf<Candidate>>;

    /// @brief Says whether @p Candidate is a view whose elements an assignment may write.
    template <typename Candidate>
    inline constexpr bool is_writable_view_v = false;

    /// @brief Is the case of a view: it neither reads a const vector nor shows an element twice.
    template <typename Element, int... Indexes>
    inline constexpr bool is_writable_view_v<Swizzle<Element, Indexes...>> =
        !std::is_const_v<Element> &&
        __builtin_popcount(((1U << Indexes) | ...)) == static_cast<int>(sizeof...(Indexes));

    /// @brief Says whether an operator of a @p Group takes @p Operand as its other side.
    ///
    /// It takes the same elements, one value for every place, or what becomes a @p Group.
    template <typename Group, typename Operand>
    inline constexpr bool is_operand_v =
        std::disjunction_v<std::is_same<GroupOf<Operand>, Group>,
                           std::is_convertible<const Operand&, GroupElement<Group>>,
                           std::is_convertible<const Operand&, Group>>;
} // namespace SushiSYCL::Api
