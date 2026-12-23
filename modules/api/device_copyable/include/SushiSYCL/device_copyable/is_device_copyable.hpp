/**************************************************************************/
/* is_device_copyable.hpp                                                 */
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
 * @file is_device_copyable.hpp
 * @brief Declares the trait of the types whose objects reach a device.
 * @author Mustafa Garip
 * @see modules/api/device_copyable/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace sycl
{
    inline namespace sushisycl_v0
    {
        /**
         * @brief Is true for a type whose objects reach a device as a copy of their bytes.
         *
         * The copy constructor and the destructor decide, since nothing is assigned. A type of the
         * standard library that holds other types counts when they do. A program may specialise the
         * trait for a class of its own.
         */
        template <typename T>
        struct is_device_copyable : std::bool_constant<std::is_trivially_copy_constructible_v<T> &&
                                                       std::is_trivially_destructible_v<T>>
        {
        };

        /// @brief Is the case of a const type.
        template <typename T>
        struct is_device_copyable<const T> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of a volatile type.
        template <typename T>
        struct is_device_copyable<volatile T> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of a type that is both.
        template <typename T>
        struct is_device_copyable<const volatile T> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of an array.
        template <typename T, std::size_t Count>
        struct is_device_copyable<T[Count]> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of a const array.
        template <typename T, std::size_t Count>
        struct is_device_copyable<const T[Count]> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of `std::array`.
        template <typename T, std::size_t Count>
        struct is_device_copyable<std::array<T, Count>> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of an array without elements.
        template <typename T>
        struct is_device_copyable<std::array<T, 0>> : std::true_type
        {
        };

        /// @brief Is the case of `std::optional`.
        template <typename T>
        struct is_device_copyable<std::optional<T>> : is_device_copyable<T>
        {
        };

        /// @brief Is the case of `std::pair`.
        template <typename First, typename Second>
        struct is_device_copyable<std::pair<First, Second>>
            : std::conjunction<is_device_copyable<First>, is_device_copyable<Second>>
        {
        };

        /// @brief Is the case of `std::variant`.
        template <typename... Types>
        struct is_device_copyable<std::variant<Types...>>
            : std::conjunction<is_device_copyable<Types>...>
        {
        };

        /// @brief Is the case of a tuple, whose copy constructor a standard library may write out.
        template <typename... Types>
        struct is_device_copyable<std::tuple<Types...>>
            : std::conjunction<is_device_copyable<Types>...>
        {
        };

        /// @brief Says whether objects of type @p T reach a device as a copy of their bytes.
        template <typename T>
        inline constexpr bool is_device_copyable_v = is_device_copyable<T>::value;
    } // namespace sushisycl_v0
} // namespace sycl
