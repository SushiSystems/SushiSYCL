/**************************************************************************/
/* hip_errors.cpp                                                         */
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
 * @file hip_errors.cpp
 * @brief Logs a failed call of HIP with HIP's words.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#include "hip_errors.hpp"

#include <SushiSYCL/logging/log.hpp>

#include "hip_log_category.hpp"

namespace SushiSYCL::HipBackend
{
    const char* hip_error_name(const HipApi& api, int error) noexcept
    {
        const char* name = nullptr;
        return api.get_error_name(error, &name) == 0 && name != nullptr ? name : "unknown error";
    }

    void log_hip_error(const HipApi& api, const char* name, int error)
    {
        const char* text = nullptr;
        const bool has_text = api.get_error_string(error, &text) == 0 && text != nullptr;
        SY_LOG_ERROR(K_HIP_LOG_CATEGORY, "{} failed with {} ({}); the command is refused", name,
                     hip_error_name(api, error), has_text ? text : "no description");
    }
} // namespace SushiSYCL::HipBackend
