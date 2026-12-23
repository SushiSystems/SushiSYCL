/**************************************************************************/
/* compile_float_format.cpp                                               */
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
 * @file compile_float_format.cpp
 * @brief Checks what the headers know about the bits of each number.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#include <SushiSYCL/device_math/float_format.hpp>

#include <limits>
#include <type_traits>

#include <SushiSYCL/device_math/half.hpp>

using SushiSYCL::DeviceMath::bits_of;
using SushiSYCL::DeviceMath::FloatFormat;
using SushiSYCL::DeviceMath::Half;
using SushiSYCL::DeviceMath::is_float_v;
using SushiSYCL::DeviceMath::number_of;
using SushiSYCL::DeviceMath::WideOf;

static_assert(is_float_v<float> && is_float_v<double> && is_float_v<Half>);
static_assert(!is_float_v<int> && !is_float_v<long double>);

static_assert(std::is_same_v<WideOf<Half>, float>);
static_assert(std::is_same_v<WideOf<float>, float>);
static_assert(std::is_same_v<WideOf<double>, double>);

static_assert(FloatFormat<float>::K_FRACTION_BITS == std::numeric_limits<float>::digits - 1);
static_assert(FloatFormat<double>::K_FRACTION_BITS == std::numeric_limits<double>::digits - 1);
static_assert(FloatFormat<float>::K_BIAS == std::numeric_limits<float>::max_exponent - 1);
static_assert(FloatFormat<double>::K_BIAS == std::numeric_limits<double>::max_exponent - 1);
static_assert(FloatFormat<Half>::K_FRACTION_BITS == 10 && FloatFormat<Half>::K_BIAS == 15);

static_assert(FloatFormat<float>::K_SIGN == 0x80000000U);
static_assert(FloatFormat<float>::K_EXPONENT == 0x7F800000U);
static_assert(FloatFormat<float>::K_FRACTION == 0x007FFFFFU);
static_assert(FloatFormat<float>::K_QUIET_NAN == 0x7FC00000U);
static_assert(FloatFormat<Half>::K_SIGN == 0x8000U && FloatFormat<Half>::K_EXPONENT == 0x7C00U);

static_assert(bits_of(1.0F) == 0x3F800000U);
static_assert(bits_of(-2.0) == 0xC000000000000000U);
static_assert(number_of<float>(0x40400000U) == 3.0F);
static_assert(number_of<Half>(0x3C00) == Half(1.0F));
