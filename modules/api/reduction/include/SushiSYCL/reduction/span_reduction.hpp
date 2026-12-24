/**************************************************************************/
/* span_reduction.hpp                                                     */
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
 * @file span_reduction.hpp
 * @brief Declares `sycl::reduction` over the variables a span shows.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <cstddef>
#include <type_traits>

#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/reduction/array_reduction_term.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>
#include <SushiSYCL/reduction/starts_from_identity.hpp>
#include <SushiSYCL/span/span.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Combines what a kernel gives its reducer into the variables @p vars shows.
         *
         * @tparam Extent The number of variables, which the type has to say.
         * @throws exception with `errc::invalid` when @p properties ask for an identity that is not
         *         known.
         */
        template <typename T, std::size_t Extent, typename BinaryOperation,
                  std::enable_if_t<Extent != dynamic_extent, int> = 0>
        [[nodiscard]] auto reduction(span<T, Extent> vars, BinaryOperation combiner,
                                     const property_list& properties = {})
        {
            using Identity = SushiSYCL::Api::DefaultIdentity<T, BinaryOperation>;
            return SushiSYCL::Api::ArrayReductionTerm<T, Extent, BinaryOperation, Identity>(
                vars.data(), combiner, Identity{},
                SushiSYCL::Api::starts_from_identity<Identity>(properties));
        }

        /// @brief Combines as above, where @p identity changes nothing under @p combiner.
        template <typename T, std::size_t Extent, typename BinaryOperation,
                  std::enable_if_t<Extent != dynamic_extent, int> = 0>
        [[nodiscard]] auto reduction(span<T, Extent> vars, const T& identity,
                                     BinaryOperation combiner, const property_list& properties = {})
        {
            using Identity = SushiSYCL::Api::GivenIdentity<T>;
            return SushiSYCL::Api::ArrayReductionTerm<T, Extent, BinaryOperation, Identity>(
                vars.data(), combiner, Identity{identity},
                SushiSYCL::Api::starts_from_identity<Identity>(properties));
        }
    } // namespace sushisycl_v0
} // namespace sycl
