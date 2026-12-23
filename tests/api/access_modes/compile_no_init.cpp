/**************************************************************************/
/* compile_no_init.cpp                                                    */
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
 * @file compile_no_init.cpp
 * @brief Checks at compile time that no_init is a property.
 * @author Mustafa Garip
 * @see tests/api/access_modes/README.md
 */

#include <SushiSYCL/access_modes/no_init.hpp>

#include <type_traits>

static_assert(sycl::is_property_v<sycl::property::no_init>);
static_assert(std::is_same_v<decltype(sycl::no_init), const sycl::property::no_init>);
static_assert(std::is_convertible_v<sycl::property::no_init, sycl::property_list>);
