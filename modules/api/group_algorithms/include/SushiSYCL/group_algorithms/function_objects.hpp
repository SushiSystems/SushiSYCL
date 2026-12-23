/**************************************************************************/
/* function_objects.hpp                                                   */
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
 * @file function_objects.hpp
 * @brief Declares the operators of reductions and scans.
 * @author Mustafa Garip
 * @see modules/api/group_algorithms/README.md
 */

#pragma once

#include <type_traits>

namespace SushiSYCL::Api
{
    /**
     * @brief Applies @p Operation to two objects of @p Operand.
     *
     * @tparam Operation A type with a static `apply(left, right)`.
     * @tparam Operand The type of both objects, or `void` to take any two.
     */
    template <typename Operation, typename Operand>
    struct FunctionObject
    {
            using AppliedOperation = Operation;

            /// @brief Returns the operation applied to @p left and @p right.
            constexpr Operand operator()(const Operand& left, const Operand& right) const
            {
                return static_cast<Operand>(Operation::apply(left, right));
            }
    };

    /// @brief Is the case of any two types.
    template <typename Operation>
    struct FunctionObject<Operation, void>
    {
            using AppliedOperation = Operation;

            /// @brief Returns the operation applied to @p left and @p right.
            template <typename Left, typename Right>
            constexpr auto operator()(const Left& left, const Right& right) const
                -> decltype(Operation::apply(left, right))
            {
                return Operation::apply(left, right);
            }
    };

    /// @brief Adds.
    struct Addition
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left + right)
            {
                return left + right;
            }
    };

    /// @brief Multiplies.
    struct Multiplication
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left * right)
            {
                return left * right;
            }
    };

    /// @brief Keeps the bits both sides have.
    struct Conjunction
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left & right)
            {
                return left & right;
            }
    };

    /// @brief Keeps the bits a side has.
    struct Disjunction
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left | right)
            {
                return left | right;
            }
    };

    /// @brief Keeps the bits one side alone has.
    struct ExclusiveDisjunction
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left ^ right)
            {
                return left ^ right;
            }
    };

    /// @brief Asks whether both sides are true.
    struct LogicalConjunction
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left && right)
            {
                return left && right;
            }
    };

    /// @brief Asks whether a side is true.
    struct LogicalDisjunction
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> decltype(left || right)
            {
                return left || right;
            }
    };

    /// @brief Takes the smaller side, the left one of two equal ones.
    struct Smaller
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> std::decay_t<decltype(right < left ? right : left)>
            {
                return right < left ? right : left;
            }
    };

    /// @brief Takes the larger side, the left one of two equal ones.
    struct Larger
    {
            template <typename Left, typename Right>
            static constexpr auto apply(const Left& left, const Right& right)
                -> std::decay_t<decltype(left < right ? right : left)>
            {
                return left < right ? right : left;
            }
    };

    /// @brief Is true for the operators below.
    template <typename Candidate, typename = void>
    inline constexpr bool is_function_object_v = false;

    /// @brief Asks for the operation behind the operator.
    template <typename Candidate>
    inline constexpr bool
        is_function_object_v<Candidate, std::void_t<typename Candidate::AppliedOperation>> = true;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Adds two objects.
        template <typename T = void>
        struct plus : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Addition, T>
        {
        };

        /// @brief Multiplies two objects.
        template <typename T = void>
        struct multiplies : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Multiplication, T>
        {
        };

        /// @brief Returns the bits both objects have.
        template <typename T = void>
        struct bit_and : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Conjunction, T>
        {
        };

        /// @brief Returns the bits an object has.
        template <typename T = void>
        struct bit_or : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Disjunction, T>
        {
        };

        /// @brief Returns the bits one object alone has.
        template <typename T = void>
        struct bit_xor : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::ExclusiveDisjunction, T>
        {
        };

        /// @brief Returns whether both objects are true.
        template <typename T = void>
        struct logical_and : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::LogicalConjunction, T>
        {
        };

        /// @brief Returns whether an object is true.
        template <typename T = void>
        struct logical_or : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::LogicalDisjunction, T>
        {
        };

        /// @brief Returns the smaller object.
        template <typename T = void>
        struct minimum : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Smaller, T>
        {
        };

        /// @brief Returns the larger object.
        template <typename T = void>
        struct maximum : SushiSYCL::Api::FunctionObject<SushiSYCL::Api::Larger, T>
        {
        };
    } // namespace sushisycl_v0
} // namespace sycl
