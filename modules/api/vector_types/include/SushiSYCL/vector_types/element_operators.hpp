/**************************************************************************/
/* element_operators.hpp                                                  */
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
 * @file element_operators.hpp
 * @brief Declares the operators of vectors, their views and math arrays.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/vector_types/each_element.hpp>
#include <SushiSYCL/vector_types/element_traits.hpp>

namespace SushiSYCL::Api
{
    /// @brief Finds the group an operator between @p Left and @p Right computes in.
    template <typename Left, typename Right, typename LeftGroup = GroupOf<Left>,
              typename RightGroup = GroupOf<Right>>
    struct SharedGroup
    {
            static constexpr bool K_IS_LEFT = is_operand_v<LeftGroup, Right>;
            static constexpr bool K_IS_RIGHT = is_operand_v<RightGroup, Left>;

            // Two groups that each take the other as an operand name no result.
            using Type =
                std::conditional_t<K_IS_LEFT, std::conditional_t<K_IS_RIGHT, void, LeftGroup>,
                                   std::conditional_t<K_IS_RIGHT, RightGroup, void>>;
    };

    /// @brief Is the case of the same elements on both sides.
    template <typename Left, typename Right, typename Group>
    struct SharedGroup<Left, Right, Group, Group>
    {
            using Type = Group;
    };

    /// @brief Is the case of a value on the left.
    template <typename Left, typename Right, typename Group>
    struct SharedGroup<Left, Right, void, Group>
    {
            using Type = std::conditional_t<is_operand_v<Group, Left>, Group, void>;
    };

    /// @brief Is the case of a value on the right.
    template <typename Left, typename Right, typename Group>
    struct SharedGroup<Left, Right, Group, void>
    {
            using Type = std::conditional_t<is_operand_v<Group, Right>, Group, void>;
    };

    /// @brief Is the case of no group at all.
    template <typename Left, typename Right>
    struct SharedGroup<Left, Right, void, void>
    {
            using Type = void;
    };

    /// @brief Says whether @p Group is a group whose elements offer @p Need.
    template <typename Group, ElementNeed Need>
    inline constexpr bool offers_v = ElementTraits<Group>::offers(Need);

    /// @brief Is the case of no group.
    template <ElementNeed Need>
    inline constexpr bool offers_v<void, Need> = false;

    /// @brief Names the group of an operand whose elements offer @p Need, if it has one.
    template <typename Operand, ElementNeed Need>
    using GroupWith = std::enable_if_t<offers_v<GroupOf<Operand>, Need>, GroupOf<Operand>>;

    /// @brief Names the group an operator computes in whose elements offer @p Need, if any.
    template <typename Left, typename Right, ElementNeed Need>
    using SharedGroupWith =
        std::enable_if_t<offers_v<typename SharedGroup<Left, Right>::Type, Need>,
                         typename SharedGroup<Left, Right>::Type>;

    /// @brief Names @p Operand without a reference and const.
    template <typename Operand>
    using PlainOf = std::remove_cv_t<std::remove_reference_t<Operand>>;

    /// @brief Names what an assignment to @p Operand gives back, if one may be made.
    ///
    /// A group is written through a reference, and a view also when it is a temporary object.
    template <typename Operand>
    using AssignedTo = std::enable_if_t<
        std::is_same_v<Operand, GroupOf<PlainOf<Operand>>&> || is_writable_view_v<PlainOf<Operand>>,
        std::conditional_t<is_writable_view_v<PlainOf<Operand>>, const PlainOf<Operand>&, Operand>>;

    /// @brief Names the group of @p Left if an operator writes its result with @p Right there.
    template <typename Left, typename Right, ElementNeed Need>
    using ChangedGroup = std::enable_if_t<is_operand_v<GroupOf<PlainOf<Left>>, Right>,
                                          GroupWith<PlainOf<Left>, Need>>;

/// @brief Declares the operator @p op and the assignment that uses it.
#define SUSHISYCL_ELEMENT_OPERATOR(op, Need)                                                       \
    template <typename Left, typename Right,                                                       \
              typename Group = SharedGroupWith<Left, Right, ElementNeed::Need>>                    \
    [[nodiscard]] friend constexpr Group operator op(const Left& left,                             \
                                                     const Right& right) noexcept                  \
    {                                                                                              \
        return each_element<Group>(                                                                \
            [](const auto& x, const auto& y)                                                       \
            {                                                                                      \
                return x op y;                                                                     \
            },                                                                                     \
            elements_like<Group>(left), elements_like<Group>(right));                              \
    }                                                                                              \
    template <typename Left, typename Right, typename Result = AssignedTo<Left>,                   \
              typename Group = ChangedGroup<Left, Right, ElementNeed::Need>>                       \
    friend constexpr Result operator op##=(Left&& left, const Right& right) noexcept               \
    {                                                                                              \
        return left = each_element<Group>(                                                         \
                   [](const auto& x, const auto& y)                                                \
                   {                                                                               \
                       return x op y;                                                              \
                   },                                                                              \
                   left, elements_like<Group>(right));                                             \
    }

/// @brief Declares the operator @p op, which answers a question for each place.
#define SUSHISYCL_ELEMENT_QUESTION(op, Need)                                                       \
    template <typename Left, typename Right,                                                       \
              typename Group = SharedGroupWith<Left, Right, ElementNeed::Need>>                    \
    [[nodiscard]] friend constexpr typename ElementTraits<Group>::Truth operator op(               \
        const Left& left, const Right& right) noexcept                                             \
    {                                                                                              \
        return each_element<typename ElementTraits<Group>::Truth>(                                 \
            [](const auto& x, const auto& y)                                                       \
            {                                                                                      \
                return x op y ? ElementTraits<Group>::K_TRUE : 0;                                  \
            },                                                                                     \
            elements_like<Group>(left), elements_like<Group>(right));                              \
    }

/// @brief Declares the operator @p op of one operand.
#define SUSHISYCL_ELEMENT_SIGN(op, Need)                                                           \
    template <typename Operand, typename Group = GroupWith<Operand, ElementNeed::Need>>            \
    [[nodiscard]] friend constexpr Group operator op(const Operand& operand) noexcept              \
    {                                                                                              \
        return each_element<Group>(                                                                \
            [](const auto& x)                                                                      \
            {                                                                                      \
                return op x;                                                                       \
            },                                                                                     \
            operand);                                                                              \
    }

/// @brief Declares the operator @p op, which changes each number by 1 with @p assignment.
#define SUSHISYCL_ELEMENT_COUNTER(op, assignment)                                                  \
    template <typename Operand, typename Result = AssignedTo<Operand>,                             \
              typename Group = GroupWith<PlainOf<Operand>, ElementNeed::Number>,                   \
              std::enable_if_t<!std::is_same_v<GroupElement<Group>, bool>, int> = 0>               \
    friend constexpr Result operator op(Operand&& operand) noexcept                                \
    {                                                                                              \
        return operand assignment GroupElement<Group>(1);                                          \
    }                                                                                              \
    template <typename Operand, typename Result = AssignedTo<Operand>,                             \
              typename Group = GroupWith<PlainOf<Operand>, ElementNeed::Number>,                   \
              std::enable_if_t<!std::is_same_v<GroupElement<Group>, bool>, int> = 0>               \
    friend constexpr Group operator op(Operand&& operand, int) noexcept                            \
    {                                                                                              \
        const Group before = operand;                                                              \
        op operand;                                                                                \
        return before;                                                                             \
    }

    /**
     * @brief Gives the types that inherit it every operator, applied to each element.
     *
     * The operators are functions of this class alone, so a compiler reads them once and finds them
     * only for operands that inherit it.
     */
    class ElementOperators
    {
            SUSHISYCL_ELEMENT_OPERATOR(+, Number)
            SUSHISYCL_ELEMENT_OPERATOR(-, Number)
            SUSHISYCL_ELEMENT_OPERATOR(*, Number)
            SUSHISYCL_ELEMENT_OPERATOR(/, Number)
            SUSHISYCL_ELEMENT_OPERATOR(%, Integer)
            SUSHISYCL_ELEMENT_OPERATOR(<<, Integer)
            SUSHISYCL_ELEMENT_OPERATOR(>>, Integer)
            SUSHISYCL_ELEMENT_OPERATOR(&, Bits)
            SUSHISYCL_ELEMENT_OPERATOR(|, Bits)
            SUSHISYCL_ELEMENT_OPERATOR(^, Bits)

            SUSHISYCL_ELEMENT_QUESTION(==, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(!=, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(<, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(>, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(<=, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(>=, Nothing)
            SUSHISYCL_ELEMENT_QUESTION(&&, Number)
            SUSHISYCL_ELEMENT_QUESTION(||, Number)

            SUSHISYCL_ELEMENT_SIGN(+, Number)
            SUSHISYCL_ELEMENT_SIGN(-, Number)
            SUSHISYCL_ELEMENT_SIGN(~, Bits)

            SUSHISYCL_ELEMENT_COUNTER(++, +=)
            SUSHISYCL_ELEMENT_COUNTER(--, -=)

            /// @brief Returns for each place whether the element is 0.
            template <typename Operand, typename Group = GroupWith<Operand, ElementNeed::Number>>
            [[nodiscard]] friend constexpr typename ElementTraits<Group>::Truth
            operator!(const Operand& operand) noexcept
            {
                return operand == GroupElement<Group>(0);
            }
    };

#undef SUSHISYCL_ELEMENT_OPERATOR
#undef SUSHISYCL_ELEMENT_QUESTION
#undef SUSHISYCL_ELEMENT_SIGN
#undef SUSHISYCL_ELEMENT_COUNTER
} // namespace SushiSYCL::Api
