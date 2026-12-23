/**************************************************************************/
/* compile_multi_ptr.cpp                                                  */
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
 * @file compile_multi_ptr.cpp
 * @brief Checks the conversions and the operators of a multi_ptr.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/multi_ptr.hpp>

#include <type_traits>

using sycl::access::address_space;
using sycl::access::decorated;

namespace MultiPtrChecks
{
    using Local = sycl::local_ptr<int>;
    using Generic = sycl::generic_ptr<int>;

    /// @brief Returns whether the operators move and read as those of a plain pointer do.
    constexpr bool moves_as_a_pointer()
    {
        int numbers[4] = {10, 11, 12, 13};
        Local pointer(numbers);
        bool holds = *pointer == 10 && pointer[2] == 12 && *(pointer + 3) == 13;
        ++pointer;
        pointer += 2;
        holds = holds && *pointer == 13 && pointer - Local(numbers) == 3;
        *pointer-- = 20;
        return holds && *pointer == 12 && numbers[3] == 20 && pointer < Local(numbers + 3);
    }

    /// @brief Returns whether a cast keeps the address.
    constexpr bool keeps_the_address()
    {
        int number = 0;
        return sycl::address_space_cast<address_space::local_space, decorated::no>(&number).get() ==
               &number;
    }
} // namespace MultiPtrChecks

using MultiPtrChecks::Generic;
using MultiPtrChecks::Local;

static_assert(MultiPtrChecks::moves_as_a_pointer());
static_assert(MultiPtrChecks::keeps_the_address());
static_assert(Local() == nullptr && Local(nullptr) == nullptr);

static_assert(std::is_convertible_v<Local, Generic>);
static_assert(!std::is_convertible_v<Generic, Local>);
static_assert(std::is_constructible_v<Local, Generic>);
static_assert(!std::is_constructible_v<sycl::global_ptr<int>, Local>);
static_assert(std::is_convertible_v<Local, sycl::local_ptr<const int>>);
static_assert(!std::is_constructible_v<Local, sycl::local_ptr<const int>>);
static_assert(std::is_convertible_v<Local, sycl::local_ptr<void>>);
static_assert(std::is_constructible_v<Local, sycl::local_ptr<void>>);
static_assert(!std::is_convertible_v<sycl::local_ptr<void>, Local>);
static_assert(std::is_convertible_v<Local, sycl::raw_local_ptr<int>>);
static_assert(
    std::is_same_v<decltype(sycl::address_space_cast<address_space::global_space, decorated::yes>(
                       static_cast<float*>(nullptr))),
                   sycl::decorated_global_ptr<float>>);
static_assert(std::is_trivially_copyable_v<Local>);
