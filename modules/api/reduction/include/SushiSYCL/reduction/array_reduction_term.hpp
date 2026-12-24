/**************************************************************************/
/* array_reduction_term.hpp                                               */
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
 * @file array_reduction_term.hpp
 * @brief Declares one reduction over an array of variables.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/device_copyable/is_device_copyable.hpp>
#include <SushiSYCL/reduction/array_partial.hpp>
#include <SushiSYCL/reduction/array_reducer.hpp>
#include <SushiSYCL/reduction/group_partial.hpp>
#include <SushiSYCL/reduction/reduction_term.hpp>

namespace SushiSYCL::Api
{
    /**
     * @brief Holds the variables of a reduction, their operator and their identity.
     *
     * Each variable is reduced as a `ReductionTerm` of its own would be.
     *
     * @tparam Identity `KnownIdentity`, `GivenIdentity` or `NoIdentity`.
     */
    template <typename Value, std::size_t Extent, typename Operator, typename Identity>
    class ArrayReductionTerm final
    {
            static_assert(sycl::is_device_copyable_v<Value>,
                          "A reduction combines values whose bytes can be copied.");

        public:
            using Partial = ArrayPartial<typename Identity::Partial, Extent>;
            using Reducer = sycl::reducer<Value, Operator, 1, Identity>;

            /// @brief Reduces to the variables from @p variables on.
            /// @param starts_over Whether what the variables hold before is left out.
            ArrayReductionTerm(Value* variables, const Operator& combiner, const Identity& identity,
                               bool starts_over)
                : variables_(variables),
                  combiner_(combiner),
                  identity_(identity),
                  starts_over_(starts_over)
            {
            }

            /// @brief Returns partial values to which nobody has added.
            [[nodiscard]] Partial start() const
            {
                return Partial(identity_.start());
            }

            /// @brief Returns the reducer that adds to @p partial.
            [[nodiscard]] Reducer reducer_over(Partial& partial) const
            {
                return Reducer(partial.elements(), combiner_, identity_);
            }

            /// @brief Combines @p later into @p total, variable by variable.
            void merge(Partial& total, const Partial& later) const
            {
                for (std::size_t place = 0; place < Extent; ++place)
                {
                    total.elements()[place].merge(combiner_, later.elements()[place]);
                }
            }

            /// @brief Returns what the group has combined; it exchanges some variables at a time.
            /// @pre Every work-item of the group calls it.
            [[nodiscard]] Partial combine_by_parts(const Partial& partial) const
            {
                constexpr std::size_t K_FITTING =
                    K_EXCHANGE_BYTES / sizeof(typename Identity::Partial);
                constexpr std::size_t K_PART = K_FITTING == 0 ? 1 : K_FITTING;
                const ArrayReductionTerm<Value, K_PART, Operator, Identity> part(
                    variables_, combiner_, identity_, starts_over_);
                Partial total = partial;
                for (std::size_t first = 0; first < Extent; first += K_PART)
                {
                    const std::size_t left = Extent - first;
                    const std::size_t count = left < K_PART ? left : K_PART;
                    auto values = part.start();
                    for (std::size_t place = 0; place < count; ++place)
                    {
                        values.elements()[place] = partial.elements()[first + place];
                    }
                    const auto combined = exchange_partials(part, values);
                    for (std::size_t place = 0; place < count; ++place)
                    {
                        total.elements()[first + place] = combined.elements()[place];
                    }
                }
                return total;
            }

            /// @brief Writes @p total to the variables.
            void finish(const Partial& total) const
            {
                for (std::size_t place = 0; place < Extent; ++place)
                {
                    total.elements()[place].finish(combiner_, variables_[place], starts_over_);
                }
            }

        private:
            Value* variables_;
            Operator combiner_;
            Identity identity_;
            bool starts_over_;
    };

    /// @brief Is the case of a reduction over an array.
    template <typename Value, std::size_t Extent, typename Operator, typename Identity>
    inline constexpr bool
        is_reduction_term_v<ArrayReductionTerm<Value, Extent, Operator, Identity>> = true;
} // namespace SushiSYCL::Api
