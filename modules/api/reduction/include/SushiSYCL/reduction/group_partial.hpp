/**************************************************************************/
/* group_partial.hpp                                                      */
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
 * @file group_partial.hpp
 * @brief Declares how the work-items of a group bring their partial values together.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/work_groups/group_algorithms.hpp>
#include <SushiSYCL/work_groups/group_kinds.hpp>

namespace SushiSYCL::Api
{
    /// @brief Bounds the bytes a group exchanges at once, since each sub-group takes as many of
    /// local memory.
    inline constexpr std::size_t K_EXCHANGE_BYTES = 256;

    /// @brief Combines two partial values of a reduction, the earlier one first.
    template <typename Term>
    struct MergePartials
    {
            using Partial = typename Term::Partial;

            const Term* term; /**< Points to the reduction. */

            /// @brief Returns @p earlier combined with @p later.
            Partial operator()(Partial earlier, const Partial& later) const
            {
                term->merge(earlier, later);
                return earlier;
            }
    };

    /// @brief Returns what the work-items of the group have combined, exchanged at once.
    /// @pre Every work-item of the group calls it, here and below.
    template <typename Term>
    [[nodiscard]] typename Term::Partial exchange_partials(const Term& term,
                                                           const typename Term::Partial& partial)
    {
        return reduce(WorkGroup{}, partial, MergePartials<Term>{&term});
    }

    /// @brief Returns the same, in parts when the partial values are large.
    template <typename Term>
    [[nodiscard]] typename Term::Partial group_partial(const Term& term,
                                                       const typename Term::Partial& partial)
    {
        if constexpr (sizeof(partial) <= K_EXCHANGE_BYTES)
        {
            return exchange_partials(term, partial);
        }
        else
        {
            return term.combine_by_parts(partial);
        }
    }
} // namespace SushiSYCL::Api
