/**************************************************************************/
/* reduction_term.hpp                                                     */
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
 * @file reduction_term.hpp
 * @brief Declares one reduction of a kernel.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/device_copyable/is_device_copyable.hpp>
#include <SushiSYCL/reduction/group_partial.hpp>
#include <SushiSYCL/reduction/reducer.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Holds the variable of a reduction, its operator and its identity.
     *
     * @tparam Identity `KnownIdentity`, `GivenIdentity` or `NoIdentity`.
     */
    template <typename Value, typename Operator, typename Identity>
    class ReductionTerm final
    {
            static_assert(sycl::is_device_copyable_v<Value>,
                          "A reduction combines values whose bytes can be copied.");

        public:
            using Partial = typename Identity::Partial;
            using Reducer = sycl::reducer<Value, Operator, 0, Identity>;

            /// @brief Reduces to @p variable.
            /// @param starts_over Whether what the variable holds before is left out.
            ReductionTerm(Value* variable, const Operator& combiner, const Identity& identity,
                          bool starts_over)
                : variable_(variable),
                  combiner_(combiner),
                  identity_(identity),
                  starts_over_(starts_over)
            {
            }

            /// @brief Returns a partial value to which nobody has added.
            [[nodiscard]] Partial start() const
            {
                return identity_.start();
            }

            /// @brief Returns the reducer that adds to @p partial.
            [[nodiscard]] Reducer reducer_over(Partial& partial) const
            {
                return Reducer(partial, combiner_, identity_);
            }

            /// @brief Combines @p later into @p total.
            void merge(Partial& total, const Partial& later) const
            {
                total.merge(combiner_, later);
            }

            /// @brief Returns what the group has combined; one variable has no parts.
            /// @pre Every work-item of the group calls it.
            [[nodiscard]] Partial combine_by_parts(const Partial& partial) const
            {
                return exchange_partials(*this, partial);
            }

            /// @brief Writes @p total to the variable.
            void finish(const Partial& total) const
            {
                total.finish(combiner_, *variable_, starts_over_);
            }

        private:
            Value* variable_;
            Operator combiner_;
            Identity identity_;
            bool starts_over_;
    };

    /// @brief Is true for the objects `sycl::reduction` returns.
    template <typename Candidate>
    inline constexpr bool is_reduction_term_v = false;

    /// @brief Is the case of such an object.
    template <typename Value, typename Operator, typename Identity>
    inline constexpr bool is_reduction_term_v<ReductionTerm<Value, Operator, Identity>> = true;
} // namespace SushiSYCL::Api
