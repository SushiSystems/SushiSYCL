/**************************************************************************/
/* vector_features.hpp                                                    */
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
 * @file vector_features.hpp
 * @brief Names everything a vector and a view of one have in common.
 * @author Mustafa Garip
 * @see modules/api/vector_types/README.md
 */

#pragma once

#include <SushiSYCL/vector_types/element_names.hpp>
#include <SushiSYCL/vector_types/element_operators.hpp>
#include <SushiSYCL/vector_types/single_element.hpp>
#include <SushiSYCL/vector_types/vector_members.hpp>
#include <SushiSYCL/vector_types/vector_views.hpp>

#ifdef SYCL_SIMPLE_SWIZZLES
#include <SushiSYCL/vector_types/simple_swizzles.hpp>
#endif

namespace SushiSYCL::Api
{
    /// @brief Names the features every program has.
    ///
    /// Each class inherits the next, since several bases without members would take up room on
    /// Windows.
    template <typename Derived, typename DataT, int Count>
    using StandardFeatures = VectorMembers<
        Derived, DataT, Count,
        VectorViews<Derived, Count,
                    ElementNames<Derived, Count,
                                 SingleElement<Derived, DataT, Count == 1, ElementOperators>>>>;

#ifdef SYCL_SIMPLE_SWIZZLES
    /// @brief Names the features, and the views named after their elements.
    template <typename Derived, typename DataT, int Count>
    using VectorFeatures = SimpleSwizzles<Derived, Count, StandardFeatures<Derived, DataT, Count>>;
#else
    /// @brief Names the features.
    template <typename Derived, typename DataT, int Count>
    using VectorFeatures = StandardFeatures<Derived, DataT, Count>;
#endif
} // namespace SushiSYCL::Api
