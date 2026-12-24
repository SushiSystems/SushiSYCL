/**************************************************************************/
/* array_reducer.hpp                                                      */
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
 * @file array_reducer.hpp
 * @brief Declares the reducer of a reduction over an array of variables.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/reduction/reducer.hpp>

namespace SushiSYCL::Api
{
    template <typename Value, std::size_t Extent, typename Operator, typename Identity>
    class ArrayReductionTerm;
} // namespace SushiSYCL::Api

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /// @brief Gives a reducer for each variable of an array.
        /// @tparam Identity Where the reduction gets its identity from.
        template <typename T, typename BinaryOperation, typename Identity>
        class reducer<T, BinaryOperation, 1, Identity>
        {
            public:
                using value_type = T;
                using binary_operation = BinaryOperation;
                static constexpr int dimensions = 1;

                reducer(const reducer&) = delete;
                reducer& operator=(const reducer&) = delete;
                reducer(reducer&&) = delete;
                reducer& operator=(reducer&&) = delete;
                ~reducer() = default;

                /// @brief Returns the reducer of the variable at @p index.
                /// @pre There is one.
                [[nodiscard]] reducer<T, BinaryOperation, 0, Identity>
                operator[](std::size_t index) const
                {
                    return reducer<T, BinaryOperation, 0, Identity>(partials_[index], combiner_,
                                                                    identity_);
                }

                /// @brief Returns the identity, when it is known.
                template <typename Source = Identity,
                          std::enable_if_t<Source::K_HAS_VALUE, int> = 0>
                [[nodiscard]] T identity() const
                {
                    return identity_.value();
                }

            private:
                template <typename Value, std::size_t Extent, typename Operator, typename Source>
                friend class SushiSYCL::Api::ArrayReductionTerm;

                /// @brief Adds to the values from @p partials on; all three outlive the reducer.
                reducer(typename Identity::Partial* partials, const BinaryOperation& combiner,
                        const Identity& identity) noexcept
                    : partials_(partials), combiner_(combiner), identity_(identity)
                {
                }

                typename Identity::Partial* partials_;
                const BinaryOperation& combiner_;
                const Identity& identity_;
        };
    } // namespace sushisycl_v0
} // namespace sycl
