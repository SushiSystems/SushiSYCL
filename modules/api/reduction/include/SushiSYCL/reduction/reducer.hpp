/**************************************************************************/
/* reducer.hpp                                                            */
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
 * @file reducer.hpp
 * @brief Declares `sycl::reducer`, through which a kernel adds to a reduction.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/group_algorithms/function_objects.hpp>

namespace SushiSYCL::Api
{
    template <typename Value, typename Operator, typename Identity>
    class ReductionTerm;

    /// @brief Says whether @p Operator is `Named<>` or `Named<Value>`.
    template <typename Operator, template <typename> class Named, typename Value>
    inline constexpr bool is_operator_v =
        std::is_same_v<Operator, Named<void>> || std::is_same_v<Operator, Named<Value>>;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Combines the values one work-item gives into a reduction.
         *
         * @tparam Identity Where the reduction gets its identity from.
         */
        template <typename T, typename BinaryOperation, int Dimensions, typename Identity>
        class reducer
        {
                static_assert(Dimensions == 0,
                              "A reduction is over one variable or an array of them.");

                /// @brief Says whether @p Accumulated is this type and may be changed.
                template <typename Accumulated>
                static constexpr bool K_IS_THIS =
                    std::is_same_v<std::remove_reference_t<Accumulated>, reducer>;

            public:
                using value_type = T;
                using binary_operation = BinaryOperation;
                static constexpr int dimensions = Dimensions;

                reducer(const reducer&) = delete;
                reducer& operator=(const reducer&) = delete;
                reducer(reducer&&) = delete;
                reducer& operator=(reducer&&) = delete;
                ~reducer() = default;

                /// @brief Combines @p partial with what the work-item has given so far.
                reducer& combine(const T& partial)
                {
                    partial_.add(combiner_, partial);
                    return *this;
                }

                /// @brief Returns the identity, when it is known.
                template <typename Source = Identity,
                          std::enable_if_t<Source::K_HAS_VALUE, int> = 0>
                [[nodiscard]] T identity() const
                {
                    return identity_.value();
                }

                /// @brief Adds @p partial.
                /// @tparam Accumulated This reducer, which an array may have made for the one
                /// expression, here and below.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> &&
                                               SushiSYCL::Api::is_operator_v<Operator, plus, T>,
                                           int> = 0>
                friend reducer& operator+=(Accumulated&& accumulated, const T& partial)
                {
                    return accumulated.combine(partial);
                }

                /// @brief Multiplies by @p partial.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> && SushiSYCL::Api::is_operator_v<
                                                                         Operator, multiplies, T>,
                                           int> = 0>
                friend reducer& operator*=(Accumulated&& accumulated, const T& partial)
                {
                    return accumulated.combine(partial);
                }

                /// @brief Keeps the bits @p partial has.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> && std::is_integral_v<T> &&
                                               SushiSYCL::Api::is_operator_v<Operator, bit_and, T>,
                                           int> = 0>
                friend reducer& operator&=(Accumulated&& accumulated, const T& partial)
                {
                    return accumulated.combine(partial);
                }

                /// @brief Adds the bits of @p partial.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> && std::is_integral_v<T> &&
                                               SushiSYCL::Api::is_operator_v<Operator, bit_or, T>,
                                           int> = 0>
                friend reducer& operator|=(Accumulated&& accumulated, const T& partial)
                {
                    return accumulated.combine(partial);
                }

                /// @brief Flips the bits of @p partial.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> && std::is_integral_v<T> &&
                                               SushiSYCL::Api::is_operator_v<Operator, bit_xor, T>,
                                           int> = 0>
                friend reducer& operator^=(Accumulated&& accumulated, const T& partial)
                {
                    return accumulated.combine(partial);
                }

                /// @brief Adds 1.
                template <typename Accumulated, typename Operator = BinaryOperation,
                          std::enable_if_t<K_IS_THIS<Accumulated> && std::is_integral_v<T> &&
                                               !std::is_same_v<T, bool> &&
                                               SushiSYCL::Api::is_operator_v<Operator, plus, T>,
                                           int> = 0>
                friend reducer& operator++(Accumulated&& accumulated)
                {
                    return accumulated.combine(T(1));
                }

            private:
                template <typename Value, typename Operator, typename Source>
                friend class SushiSYCL::Api::ReductionTerm;

                template <typename Value, typename Operator, int Size, typename Source>
                friend class reducer;

                /// @brief Adds to @p partial; all three outlive the reducer.
                reducer(typename Identity::Partial& partial, const BinaryOperation& combiner,
                        const Identity& identity) noexcept
                    : partial_(partial), combiner_(combiner), identity_(identity)
                {
                }

                typename Identity::Partial& partial_;
                const BinaryOperation& combiner_;
                const Identity& identity_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
