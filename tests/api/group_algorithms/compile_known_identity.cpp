/**************************************************************************/
/* compile_known_identity.cpp                                             */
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
 * @file compile_known_identity.cpp
 * @brief Checks the value that changes nothing under each operator.
 * @author Mustafa Garip
 * @see tests/api/group_algorithms/README.md
 */

#include <SushiSYCL/group_algorithms/known_identity.hpp>

#include <cstdint>
#include <limits>

#include <SushiSYCL/device_math/half.hpp>
#include <SushiSYCL/group_algorithms/function_objects.hpp>

using SushiSYCL::DeviceMath::Half;
using sycl::has_known_identity_v;
using sycl::known_identity_v;

static_assert(known_identity_v<sycl::plus<>, float> == 0.0F);
static_assert(known_identity_v<sycl::multiplies<int>, int> == 1);
static_assert(known_identity_v<sycl::bit_and<>, std::uint16_t> == 0xffffU);
static_assert(known_identity_v<sycl::bit_and<>, bool>);
static_assert(known_identity_v<sycl::bit_or<>, int> == 0);
static_assert(known_identity_v<sycl::bit_xor<>, int> == 0);
static_assert(known_identity_v<sycl::logical_and<>, bool>);
static_assert(!known_identity_v<sycl::logical_or<>, bool>);
static_assert(known_identity_v<sycl::minimum<>, int> == std::numeric_limits<int>::max());
static_assert(known_identity_v<sycl::minimum<>, std::uint64_t> ==
              std::numeric_limits<std::uint64_t>::max());
static_assert(known_identity_v<sycl::minimum<>, float> == std::numeric_limits<float>::infinity());
static_assert(known_identity_v<sycl::maximum<>, std::int8_t> ==
              std::numeric_limits<std::int8_t>::min());
static_assert(known_identity_v<sycl::maximum<>, unsigned> == 0U);
static_assert(known_identity_v<sycl::maximum<>, double> ==
              -std::numeric_limits<double>::infinity());

static_assert(known_identity_v<sycl::plus<>, Half> == Half(0.0F));
static_assert(known_identity_v<sycl::multiplies<>, Half> == Half(1.0F));
static_assert(known_identity_v<sycl::minimum<>, Half> > Half(65504.0F));
static_assert(known_identity_v<sycl::maximum<>, Half> < Half(-65504.0F));

static_assert(!has_known_identity_v<sycl::bit_and<>, float>);
static_assert(!has_known_identity_v<sycl::bit_or<>, Half>);
static_assert(!has_known_identity_v<int, int>);
static_assert(has_known_identity_v<sycl::plus<>, const int>);
