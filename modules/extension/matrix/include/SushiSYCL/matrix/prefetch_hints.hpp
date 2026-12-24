/**************************************************************************/
/* prefetch_hints.hpp                                                     */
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
 * @file prefetch_hints.hpp
 * @brief Declares the properties that say which cache a prefetch fills.
 * @author Mustafa Garip
 * @see modules/extension/matrix/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        namespace ext::oneapi::experimental
        {
            /// @brief Names a cache of the device, the nearest to its processors first.
            enum class cache_level
            {
                L1 = 0, /**< The first. */
                L2 = 1, /**< The second. */
                L3 = 2, /**< The third. */
                L4 = 3, /**< The fourth. */
            };

            /// @brief Says that the values are read once.
            struct nontemporal;

            /// @brief Is the property of a prefetch that names the cache to fill.
            struct prefetch_hint_key
            {
                    static constexpr std::uint64_t K_ORDER =
                        SushiSYCL::Extension::property_order("prefetch_hint");

                    template <cache_level Level, typename Hint>
                    using value_t =
                        property_value<prefetch_hint_key,
                                       std::integral_constant<cache_level, Level>, Hint>;
            };

            /// @brief Asks for the values in the cache @p Level.
            template <cache_level Level, typename Hint>
            inline constexpr prefetch_hint_key::value_t<Level, Hint> prefetch_hint;

            /// @brief Asks for the values in the first cache.
            inline constexpr prefetch_hint_key::value_t<cache_level::L1, void> prefetch_hint_L1;

            /// @brief Asks for the values in the second cache.
            inline constexpr prefetch_hint_key::value_t<cache_level::L2, void> prefetch_hint_L2;

            /// @brief Asks for the values in the third cache.
            inline constexpr prefetch_hint_key::value_t<cache_level::L3, void> prefetch_hint_L3;

            /// @brief Asks for the values in the fourth cache.
            inline constexpr prefetch_hint_key::value_t<cache_level::L4, void> prefetch_hint_L4;
        } // namespace ext::oneapi::experimental
    } // namespace sushisycl_v0
} // namespace sycl
