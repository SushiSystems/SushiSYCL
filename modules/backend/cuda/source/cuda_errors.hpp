/**************************************************************************/
/* cuda_errors.hpp                                                        */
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
 * @file cuda_errors.hpp
 * @brief Declares how a failed call of the CUDA driver is told.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <SushiSYCL/cuda/driver_api.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Returns the driver's name of the error @p error.
    [[nodiscard]] const char* cuda_error_name(const CudaApi& api, int error) noexcept;

    /// @brief Logs that the call @p name failed with @p error.
    void log_cuda_error(const CudaApi& api, const char* name, int error);
} // namespace SushiSYCL::CudaBackend
