/**************************************************************************/
/* driver_errors.hpp                                                      */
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
 * @file driver_errors.hpp
 * @brief Declares how a failed call of a driver is told.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#pragma once

#include <SushiSYCL/cuda_interface/driver_status.hpp>
#include <SushiSYCL/cuda_interface/vendor.hpp>
#include <SushiSYCL/dynamic_library/named_function.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::CudaInterface
{
    /// @brief Is the function of a driver that puts an error into words.
    using ErrorWords = NamedFunction<int(int error, const char** words)>;

    /// @brief Returns the name @p names has for @p error.
    [[nodiscard]] const char* error_name(const ErrorWords& names, int error) noexcept;

    /// @brief Logs that the function @p call failed with @p error, in the words of @p names and
    /// @p texts.
    void log_driver_error(const ErrorWords& names, const ErrorWords& texts, const char* call,
                          int error);

    /// @brief Returns what @p error, the answer of the function @p call, means and logs a failure.
    template <Vendor Type>
    Status checked(const typename Type::Api& api, const char* call, int error)
    {
        if (error != 0)
        {
            log_driver_error(api.get_error_name, api.get_error_string, call, error);
        }
        return driver_status(error);
    }
} // namespace SushiSYCL::CudaInterface
