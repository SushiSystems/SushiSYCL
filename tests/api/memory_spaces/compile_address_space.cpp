/**************************************************************************/
/* compile_address_space.cpp                                              */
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
 * @file compile_address_space.cpp
 * @brief Checks that every memory has a name of its own.
 * @author Mustafa Garip
 * @see tests/api/memory_spaces/README.md
 */

#include <SushiSYCL/memory_spaces/address_space.hpp>

using sycl::access::address_space;
using sycl::access::decorated;

static_assert(address_space::global_space != address_space::local_space);
static_assert(address_space::local_space != address_space::private_space);
static_assert(address_space::private_space != address_space::generic_space);
static_assert(decorated::no != decorated::yes && decorated::yes != decorated::legacy);
