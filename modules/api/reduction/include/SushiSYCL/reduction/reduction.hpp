/**************************************************************************/
/* reduction.hpp                                                          */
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
 * @file reduction.hpp
 * @brief Declares `sycl::reduction`, which makes a variable the result of a kernel.
 * @author Mustafa Garip
 * @see modules/api/reduction/README.md
 */

#pragma once

#include <type_traits>

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>
#include <SushiSYCL/group_algorithms/known_identity.hpp>
#include <SushiSYCL/properties/property_list.hpp>
#include <SushiSYCL/reduction/identity_source.hpp>
#include <SushiSYCL/reduction/reduction_properties.hpp>
#include <SushiSYCL/reduction/reduction_term.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Combines what a kernel gives its reducer into the variable @p var points to.
         *
         * @throws exception with `errc::invalid` when @p properties ask for an identity that is not
         *         known.
         */
        template <typename T, typename BinaryOperation>
        [[nodiscard]] auto reduction(T* var, BinaryOperation combiner,
                                     const property_list& properties = {})
        {
            constexpr bool K_IS_KNOWN = has_known_identity_v<BinaryOperation, T>;
            using Identity =
                std::conditional_t<K_IS_KNOWN, SushiSYCL::Api::KnownIdentity<T, BinaryOperation>,
                                   SushiSYCL::Api::NoIdentity<T>>;
            const bool starts_over =
                properties.has_property<property::reduction::initialize_to_identity>();
            if (starts_over && !K_IS_KNOWN)
            {
                throw exception(make_error_code(errc::invalid),
                                "a reduction starts from an identity, and nobody knows that of its "
                                "operator");
            }
            return SushiSYCL::Api::ReductionTerm<T, BinaryOperation, Identity>(
                var, combiner, Identity{}, starts_over);
        }

        /// @brief Combines as above, where @p identity changes nothing under @p combiner.
        template <typename T, typename BinaryOperation>
        [[nodiscard]] auto reduction(T* var, const T& identity, BinaryOperation combiner,
                                     const property_list& properties = {})
        {
            using Identity = SushiSYCL::Api::GivenIdentity<T>;
            return SushiSYCL::Api::ReductionTerm<T, BinaryOperation, Identity>(
                var, combiner, Identity{identity},
                properties.has_property<property::reduction::initialize_to_identity>());
        }
    } // namespace sushisycl_v0
} // namespace sycl
