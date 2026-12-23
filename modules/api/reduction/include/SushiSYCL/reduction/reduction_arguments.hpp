/**************************************************************************/
/* reduction_arguments.hpp                                                */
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
 * @file reduction_arguments.hpp
 * @brief Declares how the reductions and the kernel of a `parallel_for` are told apart.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <tuple>
#include <utility>

#include <SushiSYCL/reduction/reduction_term.hpp>
#include <SushiSYCL/reduction/term_pack.hpp>

namespace SushiSYCL::Api
{
    /// @brief Says whether @p Arguments are one or more reductions and then a kernel.
    template <typename... Arguments>
    inline constexpr bool takes_reductions_v = false;

    /// @brief Is the case of the last reduction and the kernel.
    template <typename Term, typename Kernel>
    inline constexpr bool takes_reductions_v<Term, Kernel> =
        is_reduction_term_v<Term> && !is_reduction_term_v<Kernel>;

    /// @brief Is the case of a reduction with others behind it.
    template <typename Term, typename Next, typename After, typename... Others>
    inline constexpr bool takes_reductions_v<Term, Next, After, Others...> =
        is_reduction_term_v<Term> && takes_reductions_v<Next, After, Others...>;

    /// @brief Calls @p use with the last of @p arguments and a `TermPack` of those at @p Positions.
    template <typename Use, typename Arguments, std::size_t... Positions>
    void split_arguments(const Use& use, const Arguments& arguments,
                         std::index_sequence<Positions...>)
    {
        using Terms = TermPack<std::remove_cv_t<
            std::remove_reference_t<std::tuple_element_t<Positions, Arguments>>>...>;
        use(std::get<sizeof...(Positions)>(arguments), Terms(std::get<Positions>(arguments)...));
    }

    /// @brief Calls @p use with the kernel and a `TermPack` of the reductions before it.
    /// @tparam Arguments Types for which `takes_reductions_v` holds.
    template <typename Use, typename... Arguments>
    void with_kernel_and_terms(const Use& use, const Arguments&... arguments)
    {
        split_arguments(use, std::tuple<const Arguments&...>(arguments...),
                        std::make_index_sequence<sizeof...(Arguments) - 1>());
    }
} // namespace SushiSYCL::Api
