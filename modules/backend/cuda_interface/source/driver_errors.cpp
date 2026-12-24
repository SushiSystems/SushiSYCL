/**************************************************************************/
/* driver_errors.cpp                                                      */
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
 * @file driver_errors.cpp
 * @brief Logs a failed call with the driver's words.
 * @author Mustafa Garip
 * @see modules/backend/cuda_interface/README.md
 */

#include <SushiSYCL/cuda_interface/driver_errors.hpp>

#include <SushiSYCL/logging/log.hpp>

#include "cuda_interface_log_category.hpp"

namespace SushiSYCL::CudaInterface
{
    namespace
    {
        /// @brief Returns the words of @p words for @p error, or @p otherwise.
        const char* words_for(const ErrorWords& words, int error, const char* otherwise) noexcept
        {
            const char* text = nullptr;
            return words(error, &text) == 0 && text != nullptr ? text : otherwise;
        }
    } // namespace

    const char* error_name(const ErrorWords& names, int error) noexcept
    {
        return words_for(names, error, "unknown error");
    }

    void log_driver_error(const ErrorWords& names, const ErrorWords& texts, const char* call,
                          int error)
    {
        if (error == K_LAUNCH_TIMEOUT)
        {
            SY_LOG_ERROR(K_CUDA_INTERFACE_LOG_CATEGORY,
                         "{} failed: a kernel ran past the time limit the system sets for a GPU "
                         "with a display (TdrDelay on Windows); the device is lost to this process",
                         call);
            return;
        }
        SY_LOG_ERROR(K_CUDA_INTERFACE_LOG_CATEGORY,
                     "{} failed with {} ({}); the command is refused", call,
                     error_name(names, error), words_for(texts, error, "no description"));
    }
} // namespace SushiSYCL::CudaInterface
