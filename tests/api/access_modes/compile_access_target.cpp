/**************************************************************************/
/* compile_access_target.cpp                                              */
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
 * @file compile_access_target.cpp
 * @brief Checks at compile time that the older names of the targets are there.
 * @author Mustafa Garip
 * @see tests/api/access_modes/README.md
 */

#include <SushiSYCL/access_modes/access_target.hpp>

#include <type_traits>

static_assert(sycl::target::device != sycl::target::host_task);
static_assert(std::is_same_v<sycl::access::target, sycl::target>);
static_assert(sycl::access::placeholder::false_t != sycl::access::placeholder::true_t);
