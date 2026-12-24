/**************************************************************************/
/* listed_properties.hpp                                                  */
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
 * @file listed_properties.hpp
 * @brief Declares the properties the checks of the lists use.
 * @author Mustafa Garip
 * @see tests/extension/property_lists/README.md
 */

#pragma once

#include <cstdint>
#include <type_traits>

#include <SushiSYCL/property_lists/property_order.hpp>
#include <SushiSYCL/property_lists/property_value.hpp>

namespace ListedProperties
{
    /// @brief Is a property with one number.
    struct width_key
    {
            static constexpr std::uint64_t K_ORDER = SushiSYCL::Extension::property_order("width");

            template <int Width>
            using value_t =
                sycl::ext::oneapi::experimental::property_value<width_key,
                                                                std::integral_constant<int, Width>>;
    };

    /// @brief Is a property without a parameter.
    struct shiny_key
    {
            static constexpr std::uint64_t K_ORDER = SushiSYCL::Extension::property_order("shiny");

            using value_t = sycl::ext::oneapi::experimental::property_value<shiny_key>;
    };

    /// @brief Is a property with two types.
    struct pair_key
    {
            static constexpr std::uint64_t K_ORDER = SushiSYCL::Extension::property_order("pair");

            template <typename First, typename Second>
            using value_t =
                sycl::ext::oneapi::experimental::property_value<pair_key, First, Second>;
    };

    /// @brief Asks for the width @p Width.
    template <int Width>
    inline constexpr width_key::value_t<Width> width;

    /// @brief Asks for shine.
    inline constexpr shiny_key::value_t shiny;

    /// @brief Asks for two types.
    template <typename First, typename Second>
    inline constexpr pair_key::value_t<First, Second> pair;
} // namespace ListedProperties
