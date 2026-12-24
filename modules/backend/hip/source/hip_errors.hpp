/**************************************************************************/
/* hip_errors.hpp                                                         */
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
 * @file hip_errors.hpp
 * @brief Declares how a failed call of HIP is told.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <SushiSYCL/hip/driver_api.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Returns HIP's name of the error @p error.
    [[nodiscard]] const char* hip_error_name(const HipApi& api, int error) noexcept;

    /// @brief Logs that the call @p name failed with @p error.
    void log_hip_error(const HipApi& api, const char* name, int error);
} // namespace SushiSYCL::HipBackend
