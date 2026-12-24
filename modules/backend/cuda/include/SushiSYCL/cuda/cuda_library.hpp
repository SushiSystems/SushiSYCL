/**************************************************************************/
/* cuda_library.hpp                                                       */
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
 * @file cuda_library.hpp
 * @brief Declares what loads the CUDA driver.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <functional>
#include <memory>
#include <string>

#include <SushiSYCL/cuda/driver_api.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Holds the functions of the driver, or why there are none.
    struct LoadedCudaApi
    {
            std::shared_ptr<const CudaApi> api; /**< Keeps the driver loaded; null without one. */
            std::string problem;                /**< Says why there is none. */
    };

    /// @brief Finds the driver.
    using CudaApiLoader = std::function<LoadedCudaApi()>;

    /// @brief Loads the driver of this machine; it must know the CUDA Driver API 12.0.
    [[nodiscard]] LoadedCudaApi load_cuda_api();
} // namespace SushiSYCL::CudaBackend
