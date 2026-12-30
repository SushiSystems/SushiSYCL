/**************************************************************************/
/* compile_complex_library.cpp                                            */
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
 * @file compile_complex_library.cpp
 * @brief Checks that a device pass accepts every function of `std::complex`.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__)
#include <complex>

#include <SushiSYCL/device_math/complex_library.hpp>
#include <SushiSYCL/device_math/library_functions.hpp>
#include <SushiSYCL/device_math/microsoft_complex_library.hpp>

/// @brief Writes the results of the operations and functions of complex numbers.
template <typename Number>
__attribute__((sycl_device)) void use_complex_numbers(std::complex<Number>* result,
                                                      const std::complex<Number>& x,
                                                      const std::complex<Number>& y)
{
    *result++ = x * y + x / y - x / y.real();
    *result++ = std::abs(x) + std::arg(x) + std::norm(x);
    *result++ = std::exp(x) + std::log(x) + std::log10(x) + std::sqrt(x);
    *result++ = std::pow(x, y) + std::pow(x, y.real()) + std::pow(x.real(), y);
    *result++ = std::cos(x) + std::sin(x) + std::tan(x);
    *result++ = std::cosh(x) + std::sinh(x) + std::tanh(x);
    *result++ = std::acos(x) + std::asin(x) + std::atan(x);
    *result++ = std::acosh(x) + std::asinh(x) + std::atanh(x);
    *result = std::polar(x.real(), y.real()) + std::proj(x) + std::conj(x);
}

template void use_complex_numbers(std::complex<float>* result, const std::complex<float>& x,
                                  const std::complex<float>& y);
template void use_complex_numbers(std::complex<double>* result, const std::complex<double>& x,
                                  const std::complex<double>& y);
#endif
