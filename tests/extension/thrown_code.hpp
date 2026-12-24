/**************************************************************************/
/* thrown_code.hpp                                                        */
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
 * @file thrown_code.hpp
 * @brief Tells which SYCL error an action throws.
 * @author Mustafa Garip
 * @see tests/extension/thrown_code.hpp/README.md
 */

#pragma once

#include <SushiSYCL/exceptions/errc.hpp>
#include <SushiSYCL/exceptions/exception.hpp>

/// @brief Returns the code of the SYCL exception @p action throws, or `errc::success`.
template <typename Action>
[[nodiscard]] sycl::errc thrown_code(const Action& action)
{
    try
    {
        action();
    }
    catch (const sycl::exception& error)
    {
        return static_cast<sycl::errc>(error.code().value());
    }
    return sycl::errc::success;
}
