/**************************************************************************/
/* compile_properties.cpp                                                 */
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
 * @file compile_properties.cpp
 * @brief Checks what a list of properties holds and that its order does not matter.
 * @author Mustafa Garip
 * @see tests/extension/property_lists/README.md
 */

#include <SushiSYCL/property_lists/properties.hpp>

#include <type_traits>

#include "listed_properties.hpp"

namespace
{
    using ListedProperties::pair;
    using ListedProperties::pair_key;
    using ListedProperties::shiny;
    using ListedProperties::shiny_key;
    using ListedProperties::width;
    using ListedProperties::width_key;
    using sycl::ext::oneapi::experimental::empty_properties_t;
    using sycl::ext::oneapi::experimental::is_property_list_v;
    using sycl::ext::oneapi::experimental::properties;

    constexpr properties K_WIDE_AND_SHINY{width<16>, shiny};
    using WideAndShiny = std::remove_const_t<decltype(K_WIDE_AND_SHINY)>;

    /// @brief Is true when a list of @p Kept can be made from an object of type @p Given.
    template <typename Kept, typename Given>
    inline constexpr bool takes_v = std::is_constructible_v<Kept, Given>;
} // namespace

static_assert(std::is_same_v<WideAndShiny, decltype(properties{shiny, width<16>})>);
static_assert(!std::is_same_v<WideAndShiny, decltype(properties{shiny, width<32>})>);
static_assert(std::is_same_v<empty_properties_t, decltype(properties{})>);
static_assert(std::is_empty_v<WideAndShiny> && std::is_trivially_copyable_v<WideAndShiny>);

static_assert(K_WIDE_AND_SHINY.has_property<width_key>());
static_assert(K_WIDE_AND_SHINY.has_property<shiny_key>());
static_assert(!K_WIDE_AND_SHINY.has_property<pair_key>());
static_assert(!empty_properties_t::has_property<shiny_key>());

static_assert(K_WIDE_AND_SHINY.get_property<width_key>().value == 16);
static_assert(properties{shiny, pair<int, char>}.get_property<pair_key>() == pair<int, char>);

static_assert(is_property_list_v<WideAndShiny> && is_property_list_v<empty_properties_t>);
static_assert(!is_property_list_v<shiny_key::value_t>);

static_assert(!takes_v<empty_properties_t, shiny_key::value_t>);
static_assert(!takes_v<empty_properties_t, int>);
