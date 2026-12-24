/**************************************************************************/
/* cuda_errors.cpp                                                        */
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
 * @file cuda_errors.cpp
 * @brief Logs a failed call of the CUDA driver with the driver's words.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#include "cuda_errors.hpp"

#include <SushiSYCL/logging/log.hpp>

#include "cuda_log_category.hpp"

namespace SushiSYCL::CudaBackend
{
    const char* cuda_error_name(const CudaApi& api, int error) noexcept
    {
        const char* name = nullptr;
        return api.get_error_name(error, &name) == 0 && name != nullptr ? name : "unknown error";
    }

    void log_cuda_error(const CudaApi& api, const char* name, int error)
    {
        if (error == K_ERROR_LAUNCH_TIMEOUT)
        {
            SY_LOG_ERROR(K_CUDA_LOG_CATEGORY,
                         "{} failed: a kernel ran past the time limit the system sets for a GPU "
                         "with a display (TdrDelay on Windows); the device is lost to this process",
                         name);
            return;
        }
        const char* text = nullptr;
        const bool has_text = api.get_error_string(error, &text) == 0 && text != nullptr;
        SY_LOG_ERROR(K_CUDA_LOG_CATEGORY, "{} failed with {} ({}); the command is refused", name,
                     cuda_error_name(api, error), has_text ? text : "no description");
    }
} // namespace SushiSYCL::CudaBackend
