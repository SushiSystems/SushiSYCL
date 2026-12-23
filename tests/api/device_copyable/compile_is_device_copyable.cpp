/**************************************************************************/
/* compile_is_device_copyable.cpp                                         */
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
 * @file compile_is_device_copyable.cpp
 * @brief Checks the types whose objects reach a device.
 * @author Mustafa Garip
 * @see tests/api/device_copyable/README.md
 */

#include <SushiSYCL/device_copyable/is_device_copyable.hpp>

#include <array>
#include <optional>
#include <string>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

namespace DeviceCopyableChecks
{
    /// @brief Holds numbers alone.
    struct Plain
    {
            int count;
            float weight;
    };

    /// @brief Counts its copies, and is declared to be copied by its bytes.
    struct Declared
    {
            Declared() = default;
            Declared(const Declared& other) : copies(other.copies + 1)
            {
            }
            int copies = 0;
    };

    /// @brief Counts its copies and is declared nowhere.
    struct Undeclared
    {
            Undeclared() = default;
            Undeclared(const Undeclared& other) : copies(other.copies + 1)
            {
            }
            int copies = 0;
    };
} // namespace DeviceCopyableChecks

using DeviceCopyableChecks::Declared;
using DeviceCopyableChecks::Plain;
using DeviceCopyableChecks::Undeclared;

template <>
struct sycl::is_device_copyable<Declared> : std::true_type
{
};

using sycl::is_device_copyable_v;

static_assert(is_device_copyable_v<int>);
static_assert(is_device_copyable_v<Plain>);
static_assert(is_device_copyable_v<const volatile Plain*>);
static_assert(is_device_copyable_v<const Plain[4]>);
static_assert(!is_device_copyable_v<std::string>);
static_assert(!is_device_copyable_v<Undeclared>);

static_assert(is_device_copyable_v<Declared>);
static_assert(is_device_copyable_v<const Declared>);
static_assert(is_device_copyable_v<volatile Declared>);
static_assert(is_device_copyable_v<const volatile Declared>);
static_assert(is_device_copyable_v<Declared[2]>);
static_assert(is_device_copyable_v<const Declared[2][3]>);

static_assert(is_device_copyable_v<std::array<Declared, 3>>);
static_assert(is_device_copyable_v<std::array<Undeclared, 0>>);
static_assert(is_device_copyable_v<std::optional<Declared>>);
static_assert(is_device_copyable_v<std::pair<int, Declared>>);
static_assert(is_device_copyable_v<std::tuple<int, Declared, std::tuple<float>>>);
static_assert(is_device_copyable_v<std::tuple<>>);
static_assert(is_device_copyable_v<std::variant<int, Declared>>);
static_assert(!is_device_copyable_v<std::array<Undeclared, 3>>);
static_assert(!is_device_copyable_v<std::optional<std::string>>);
static_assert(!is_device_copyable_v<std::pair<std::string, int>>);
static_assert(!is_device_copyable_v<std::pair<int, Undeclared>>);
static_assert(!is_device_copyable_v<std::tuple<int, Undeclared>>);
static_assert(!is_device_copyable_v<std::variant<int, std::string>>);
