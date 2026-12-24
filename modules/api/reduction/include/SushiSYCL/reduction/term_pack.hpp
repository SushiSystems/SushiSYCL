/**************************************************************************/
/* term_pack.hpp                                                          */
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
 * @file term_pack.hpp
 * @brief Declares the reductions of one kernel, combined together.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <SushiSYCL/reduction/group_partial.hpp>

namespace SushiSYCL::Api
{
    /// @brief Treats one or more reductions as one.
    /// @tparam Terms Each a `ReductionTerm` or an `ArrayReductionTerm`.
    template <typename... Terms>
    class TermPack;

    /// @brief Is the end of the list.
    template <typename Term>
    class TermPack<Term> final
    {
        public:
            using Partial = typename Term::Partial;

            /// @brief Holds @p term.
            explicit TermPack(const Term& term) : term_(term)
            {
            }

            /// @brief Returns partial values to which nobody has added.
            [[nodiscard]] Partial start() const
            {
                return term_.start();
            }

            /// @brief Calls @p use with @p earlier and a reducer that adds to @p partial.
            template <typename Use, typename... Reducers>
            void with_reducers(Partial& partial, const Use& use, Reducers&... earlier) const
            {
                typename Term::Reducer reducer = term_.reducer_over(partial);
                use(earlier..., reducer);
            }

            /// @brief Combines @p later into @p total.
            void merge(Partial& total, const Partial& later) const
            {
                term_.merge(total, later);
            }

            /// @brief Returns what the group has combined.
            /// @pre Every work-item of the group calls it, here and below.
            [[nodiscard]] Partial combine_by_parts(const Partial& partial) const
            {
                return term_.combine_by_parts(partial);
            }

            /// @brief Writes @p total to the variables.
            void finish(const Partial& total) const
            {
                term_.finish(total);
            }

        private:
            Term term_;
    };

    /// @brief Holds the first reduction and those behind it.
    template <typename Term, typename Next, typename... Others>
    class TermPack<Term, Next, Others...> final
    {
        public:
            using Rest = TermPack<Next, Others...>;

            /// @brief Holds one partial value for each reduction.
            struct Partial
            {
                    typename Term::Partial first; /**< Belongs to the first one. */
                    typename Rest::Partial rest;  /**< Belongs to the others. */
            };

            /// @brief Holds @p term, @p next and @p others.
            TermPack(const Term& term, const Next& next, const Others&... others)
                : first_(term), rest_(next, others...)
            {
            }

            /// @brief Returns partial values to which nobody has added.
            [[nodiscard]] Partial start() const
            {
                return {first_.start(), rest_.start()};
            }

            /// @brief Calls @p use with @p earlier and a reducer for each partial value, in order.
            template <typename Use, typename... Reducers>
            void with_reducers(Partial& partial, const Use& use, Reducers&... earlier) const
            {
                typename Term::Reducer reducer = first_.reducer_over(partial.first);
                rest_.with_reducers(partial.rest, use, earlier..., reducer);
            }

            /// @brief Combines @p later into @p total.
            void merge(Partial& total, const Partial& later) const
            {
                first_.merge(total.first, later.first);
                rest_.merge(total.rest, later.rest);
            }

            /// @brief Returns what the group has combined, the first reduction before the others.
            [[nodiscard]] Partial combine_by_parts(const Partial& partial) const
            {
                return {group_partial(first_, partial.first), group_partial(rest_, partial.rest)};
            }

            /// @brief Writes @p total to the variables.
            void finish(const Partial& total) const
            {
                first_.finish(total.first);
                rest_.finish(total.rest);
            }

        private:
            Term first_;
            Rest rest_;
    };
} // namespace SushiSYCL::Api
