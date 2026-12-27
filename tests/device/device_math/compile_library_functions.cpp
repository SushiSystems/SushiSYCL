/**************************************************************************/
/* compile_library_functions.cpp                                          */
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
 * @file compile_library_functions.cpp
 * @brief Checks that a device pass finds every math function of `<cmath>`.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)
#include <cmath>

#include <SushiSYCL/device_math/library_functions.hpp>

/// @brief Writes the results of the functions of one number.
template <typename Number>
__attribute__((sycl_device)) void use_functions_of_one_number(Number* result, Number x)
{
    *result++ = std::acos(x) + std::acosh(x) + std::asin(x) + std::asinh(x);
    *result++ = std::atan(x) + std::atanh(x) + std::cbrt(x) + std::ceil(x);
    *result++ = std::cos(x) + std::cosh(x) + std::erf(x) + std::erfc(x);
    *result++ = std::exp(x) + std::exp2(x) + std::expm1(x) + std::fabs(x);
    *result++ = std::floor(x) + std::lgamma(x) + std::log(x) + std::log10(x);
    *result++ = std::log1p(x) + std::log2(x) + std::logb(x) + std::nearbyint(x);
    *result++ = std::rint(x) + std::round(x) + std::sin(x) + std::sinh(x);
    *result++ = std::sqrt(x) + std::tan(x) + std::tanh(x) + std::tgamma(x);
    *result++ = std::trunc(x) + static_cast<Number>(std::signbit(x) ? 1 : 0);
}

/// @brief Writes the results of the functions that round to an integer.
template <typename Number>
__attribute__((sycl_device)) void use_functions_to_integers(long long* result, Number x)
{
    *result++ = std::ilogb(x);
    *result++ = std::llrint(x);
    *result++ = std::llround(x);
    *result++ = std::lrint(x);
    *result++ = std::lround(x);
}

/// @brief Writes the results of the functions of several numbers.
template <typename Number>
__attribute__((sycl_device)) void use_functions_of_numbers(Number* result, Number x, Number y,
                                                           int* whole)
{
    *result++ = std::atan2(x, y) + std::copysign(x, y) + std::fdim(x, y) + std::fma(x, y, x);
    *result++ = std::fmax(x, y) + std::fmin(x, y) + std::fmod(x, y) + std::hypot(x, y);
    *result++ = std::hypot(x, y, x) + std::ldexp(x, 3) + std::nextafter(x, y) + std::pow(x, y);
    *result++ = std::pow(x, 3) + std::remainder(x, y) + std::scalbln(x, 3L) + std::scalbn(x, 3);
    *result++ = std::frexp(x, whole) + std::remquo(x, y, whole);
    *result = std::modf(x, result + 1);
}

template void use_functions_of_one_number(float* result, float x);
template void use_functions_of_one_number(double* result, double x);
template void use_functions_to_integers(long long* result, float x);
template void use_functions_to_integers(long long* result, double x);
template void use_functions_of_numbers(float* result, float x, float y, int* whole);
template void use_functions_of_numbers(double* result, double x, double y, int* whole);
#endif
