/**************************************************************************/
/* missing_answer.hpp                                                     */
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
 * @file missing_answer.hpp
 * @brief Asks the host a question it has no answer to.
 * @author Mustafa Garip
 * @see tests/extension/intel_descriptors/README.md
 */

#pragma once

#include <system_error>

#include <SushiSYCL/devices/device.hpp>
#include <SushiSYCL/exceptions/exception.hpp>

/// @brief Returns the code the CPU throws when it is asked @p Descriptor, or none.
template <typename Descriptor>
std::error_code refusal_of()
{
    const sycl::device cpu = sycl::device::get_devices(sycl::info::device_type::cpu).front();
    try
    {
        static_cast<void>(cpu.get_info<Descriptor>());
    }
    catch (const sycl::exception& error)
    {
        return error.code();
    }
    return {};
}
