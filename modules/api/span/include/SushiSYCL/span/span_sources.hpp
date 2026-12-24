/**************************************************************************/
/* span_sources.hpp                                                       */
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
 * @file span_sources.hpp
 * @brief Declares which objects a span may show the elements of.
 * @author Mustafa Garip
 * @see modules/api/span/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <iterator>
#include <type_traits>
#include <utility>

#include <SushiSYCL/span/span_size.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        template <typename ElementType, std::size_t Extent>
        class span;
    } // namespace sushisycl_v0
} // namespace sycl

namespace SushiSYCL::Api
{
    /// @brief Says whether @p To is @p From with the same or more qualifiers.
    template <typename From, typename To>
    inline constexpr bool is_shown_as_v = std::is_convertible_v<From (*)[], To (*)[]>;

    /// @brief Says whether @p Count elements fit a span of @p Extent.
    template <std::size_t Count, std::size_t Extent>
    inline constexpr bool fits_extent_v = Extent == sycl::dynamic_extent || Count == Extent;

    /// @brief Is true for the types a span has a constructor of its own for.
    template <typename Candidate>
    inline constexpr bool has_own_constructor_v = std::is_array_v<Candidate>;

    /// @brief Is the case of a span.
    template <typename Element, std::size_t Extent>
    inline constexpr bool has_own_constructor_v<sycl::span<Element, Extent>> = true;

    /// @brief Is the case of `std::array`.
    template <typename Element, std::size_t Count>
    inline constexpr bool has_own_constructor_v<std::array<Element, Count>> = true;

    /// @brief Is the type of the elements `std::data` gives for a @p Range.
    template <typename Range>
    using RangeElement = std::remove_pointer_t<decltype(std::data(std::declval<Range&>()))>;

    /// @brief Is false for what is no range of elements that lie side by side.
    template <typename Range, typename Element, typename = void>
    inline constexpr bool is_range_of_v = false;

    /**
     * @brief Is the case of a range `std::data` and `std::size` take.
     *
     * One that is about to end shows constant elements alone, as an argument of a call may.
     * @tparam Range What a forwarding reference deduces.
     */
    template <typename Range, typename Element>
    inline constexpr bool is_range_of_v<
        Range, Element,
        std::void_t<RangeElement<Range>, decltype(std::size(std::declval<Range&>()))>> =
        !has_own_constructor_v<std::remove_cv_t<std::remove_reference_t<Range>>> &&
        (std::is_lvalue_reference_v<Range> || std::is_const_v<Element>) &&
        is_shown_as_v<RangeElement<Range>, Element>;
} // namespace SushiSYCL::Api
