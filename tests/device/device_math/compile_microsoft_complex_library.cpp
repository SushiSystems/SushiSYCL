/**************************************************************************/
/* compile_microsoft_complex_library.cpp                                  */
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
 * @file compile_microsoft_complex_library.cpp
 * @brief Checks that the exponentials for Microsoft's `<complex>` agree with its declarations.
 * @author Mustafa Garip
 * @see tests/device/device_math/README.md
 */

#if defined(__SYCL_DEVICE_ONLY__) && defined(_WIN32)
#include <complex>

#include <SushiSYCL/device_math/microsoft_complex_library.hpp>

/// @brief Writes a product of each exponential and returns the kind of the last one.
__attribute__((sycl_device)) short use_exponentials(double* wide, float* narrow)
{
    wide[0] = _Cosh(wide[0], wide[1]) + _Sinh(wide[0], wide[1]);
    narrow[0] = _FCosh(narrow[0], narrow[1]) + _FSinh(narrow[0], narrow[1]);
    return static_cast<short>(_Exp(wide, wide[1], 0) + _FExp(narrow, narrow[1], 0));
}
#endif
