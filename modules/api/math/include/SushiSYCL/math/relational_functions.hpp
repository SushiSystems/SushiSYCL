/**************************************************************************/
/* relational_functions.hpp                                               */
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
 * @file relational_functions.hpp
 * @brief Declares the functions that compare numbers and choose by the answer.
 * @author Mustafa Garip
 * @see modules/api/math/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_math/bit_functions.hpp>
#include <SushiSYCL/device_math/choice_functions.hpp>
#include <SushiSYCL/math/apply_to_operands.hpp>
#include <SushiSYCL/math/operand_values.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>
#include <SushiSYCL/vector_types/half.hpp>

namespace SushiSYCL::Api
{
    /// @brief Names what a question about each number of @p Group is answered with.
    template <typename Group>
    using TruthOf = typename ElementTraits<Group>::Truth;

    /// @brief Returns the answers of @p question for the numbers at each place.
    template <typename Group, typename Question, typename... Operands>
    [[nodiscard]] constexpr TruthOf<Group> ask_each(const Question& question,
                                                    const Operands&... operands) noexcept
    {
        return each_element<TruthOf<Group>>(
            [&question](const auto&... numbers)
            {
                return question(numbers...) ? ElementTraits<Group>::K_TRUE : 0;
            },
            operands...);
    }

    /// @brief Says whether an element chosen by counts as true.
    ///
    /// In a vector its first bit decides, in a math array of `bool` its value.
    struct IsChosen
    {
            template <typename Element>
            [[nodiscard]] constexpr bool operator()(const Element& element) const noexcept
            {
                if constexpr (std::is_same_v<Element, bool>)
                {
                    return element;
                }
                else
                {
                    return static_cast<std::make_signed_t<Element>>(element) < 0;
                }
            }
    };

    /// @brief Counts the elements of @p operand that count as true.
    template <typename Operand>
    [[nodiscard]] constexpr int count_chosen(const Operand& operand) noexcept
    {
        int count = 0;
        for (typename ElementTraits<Operand>::Index index = 0;
             index < ElementTraits<Operand>::K_COUNT; ++index)
        {
            count += IsChosen{}(operand[index]) ? 1 : 0;
        }
        return count;
    }

    /// @brief Says whether @p Group is a math array.
    template <typename Group>
    inline constexpr bool is_array_v =
        std::is_same_v<TruthOf<Group>, typename ElementTraits<Group>::template Rebind<bool>>;

    /// @brief Names what `any` and `all` return for a @p Operand of `bool` or signed integers.
    template <typename Operand, typename Element = GroupElement<Operand>>
    using ChosenAnswer =
        std::enable_if_t<is_array_v<GroupOf<Operand>>
                             ? std::is_same_v<Element, bool> ||
                                   (is_counted_v<Element> && std::is_signed_v<Element>)
                             : is_counted_v<Element> && std::is_signed_v<Element>,
                         std::conditional_t<is_array_v<GroupOf<Operand>>, bool, int>>;

    /// @brief Says whether @p Choice picks between the numbers of @p Group.
    template <typename Group, typename Choice, bool IsArray = is_array_v<Group>>
    inline constexpr bool is_choice_v = std::is_same_v<GroupOf<Choice>, TruthOf<Group>>;

    /// @brief Is the case of a vector, whose choice also holds integers without a sign.
    template <typename Group, typename Choice>
    inline constexpr bool is_choice_v<Group, Choice, false> =
        std::is_same_v<GroupOf<Choice>, TruthOf<Group>> ||
        std::is_same_v<GroupOf<Choice>,
                       ReplacedBy<Group, DeviceMath::IntegerLike<GroupElement<Group>, false>>>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
/// @brief Declares @p name of two numbers, whose answer is the expression that follows.
#define SUSHISYCL_RELATION(name, ...)                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(float x, float y) noexcept                                             \
    {                                                                                              \
        return __VA_ARGS__;                                                                        \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(double x, double y) noexcept                                           \
    {                                                                                              \
        return __VA_ARGS__;                                                                        \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(half x, half y) noexcept                                               \
    {                                                                                              \
        return __VA_ARGS__;                                                                        \
    }                                                                                              \
    template <typename NonScalar1, typename NonScalar2,                                            \
              typename Group = SushiSYCL::Api::FloatGroup<NonScalar1, NonScalar2>>                 \
    [[nodiscard]] SushiSYCL::Api::TruthOf<Group> name(const NonScalar1& left,                      \
                                                      const NonScalar2& right) noexcept            \
    {                                                                                              \
        return SushiSYCL::Api::ask_each<Group>(                                                    \
            [](const auto& x, const auto& y)                                                       \
            {                                                                                      \
                return __VA_ARGS__;                                                                \
            },                                                                                     \
            left, right);                                                                          \
    }

/// @brief Declares @p name of one number, which @p Question answers.
#define SUSHISYCL_CLASSIFICATION(name, Question)                                                   \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(float x) noexcept                                                      \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Question{}(x);                                               \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(double x) noexcept                                                     \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Question{}(x);                                               \
    }                                                                                              \
    template <typename = void>                                                                     \
    [[nodiscard]] bool name(half x) noexcept                                                       \
    {                                                                                              \
        return SushiSYCL::DeviceMath::Question{}(x);                                               \
    }                                                                                              \
    template <typename NonScalar, typename Group = SushiSYCL::Api::FloatGroup<NonScalar>>          \
    [[nodiscard]] SushiSYCL::Api::TruthOf<Group> name(const NonScalar& x) noexcept                 \
    {                                                                                              \
        return SushiSYCL::Api::ask_each<Group>(SushiSYCL::DeviceMath::Question{}, x);              \
    }

        SUSHISYCL_RELATION(isequal, x == y)
        SUSHISYCL_RELATION(isnotequal, x != y)
        SUSHISYCL_RELATION(isgreater, x > y)
        SUSHISYCL_RELATION(isgreaterequal, x >= y)
        SUSHISYCL_RELATION(isless, x < y)
        SUSHISYCL_RELATION(islessequal, x <= y)
        SUSHISYCL_RELATION(islessgreater, x<y || x> y)
        SUSHISYCL_RELATION(isordered, x == x && y == y)
        SUSHISYCL_RELATION(isunordered, x != x || y != y)

        SUSHISYCL_CLASSIFICATION(isfinite, IsFinite)
        SUSHISYCL_CLASSIFICATION(isinf, IsInf)
        SUSHISYCL_CLASSIFICATION(isnan, IsNan)
        SUSHISYCL_CLASSIFICATION(isnormal, IsNormal)
        SUSHISYCL_CLASSIFICATION(signbit, SignBit)

#undef SUSHISYCL_RELATION
#undef SUSHISYCL_CLASSIFICATION

        /// @brief Returns whether an element counts as true: in a vector its first bit, else itself.
        template <typename GenInt, typename Answer = SushiSYCL::Api::ChosenAnswer<GenInt>>
        [[nodiscard]] Answer any(const GenInt& x) noexcept
        {
            return static_cast<Answer>(SushiSYCL::Api::count_chosen(x) > 0);
        }

        /// @brief Returns whether every element counts as true.
        template <typename GenInt, typename Answer = SushiSYCL::Api::ChosenAnswer<GenInt>>
        [[nodiscard]] Answer all(const GenInt& x) noexcept
        {
            constexpr int K_COUNT = SushiSYCL::Api::ElementTraits<GenInt>::K_COUNT;
            return static_cast<Answer>(SushiSYCL::Api::count_chosen(x) == K_COUNT);
        }

        /// @brief Returns whether the integer @p x has its first bit set.
        template <typename GenInt,
                  std::enable_if_t<SushiSYCL::Api::is_counted_v<GenInt> && std::is_signed_v<GenInt>,
                                   int> = 0>
        [[nodiscard]] [[deprecated("compare the integer with 0")]] bool any(GenInt x) noexcept
        {
            return x < 0;
        }

        /// @brief Returns whether the integer @p x has its first bit set.
        template <typename GenInt,
                  std::enable_if_t<SushiSYCL::Api::is_counted_v<GenInt> && std::is_signed_v<GenInt>,
                                   int> = 0>
        [[nodiscard]] [[deprecated("compare the integer with 0")]] bool all(GenInt x) noexcept
        {
            return x < 0;
        }

        /// @brief Returns the bits of @p b where @p c has a set bit, and those of @p a elsewhere.
        template <typename GenType1, typename GenType2, typename GenType3,
                  typename Result = SushiSYCL::Api::NumberValues<GenType1, GenType2, GenType3>>
        [[nodiscard]] Result bitselect(const GenType1& a, const GenType2& b,
                                       const GenType3& c) noexcept
        {
            return SushiSYCL::Api::apply_to_operands<Result>(SushiSYCL::DeviceMath::Bitselect{}, a,
                                                             b, c);
        }

        /// @brief Returns @p b if @p c is true, else @p a.
        template <typename Scalar, typename = SushiSYCL::Api::NumberValues<Scalar>,
                  std::enable_if_t<!SushiSYCL::Api::is_group_v<Scalar>, int> = 0>
        [[nodiscard]] Scalar select(Scalar a, Scalar b, bool c) noexcept
        {
            return c ? b : a;
        }

        /// @brief Returns at each place the number of @p b if that of @p c counts as true, else of @p a.
        /// @tparam NonScalar3 Holds integers as large as the numbers, or `bool` for math arrays.
        template <typename NonScalar1, typename NonScalar2, typename NonScalar3,
                  typename Result = SushiSYCL::Api::NumberGroup<NonScalar1, NonScalar2>,
                  std::enable_if_t<SushiSYCL::Api::is_choice_v<Result, NonScalar3>, int> = 0>
        [[nodiscard]] Result select(const NonScalar1& a, const NonScalar2& b,
                                    const NonScalar3& c) noexcept
        {
            return SushiSYCL::Api::each_element<Result>(
                [](const auto& refused, const auto& chosen, const auto& choice)
                {
                    return SushiSYCL::Api::IsChosen{}(choice) ? chosen : refused;
                },
                a, b, c);
        }
    } // namespace sushisycl_v0
} // namespace sycl
