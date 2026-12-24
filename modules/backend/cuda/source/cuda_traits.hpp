/**************************************************************************/
/* cuda_traits.hpp                                                        */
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
 * @file cuda_traits.hpp
 * @brief Declares what the CUDA driver tells about a GPU.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <cstdint>
#include <optional>
#include <string>

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/gpu_driver/gpu_traits.hpp>

namespace SushiSYCL::CudaBackend
{
    /// @brief Reads the traits of the device @p device, driven by @p driver_version.
    [[nodiscard]] GpuBackend::GpuTraits read_cuda_traits(const CudaApi& api, int device,
                                                         std::string driver_version);

    /// @brief Returns how many bytes of the device @p device are free now, or nothing when the
    /// driver refuses the question.
    [[nodiscard]] std::optional<std::uint64_t> read_cuda_free_memory(const CudaApi& api,
                                                                     int device);
} // namespace SushiSYCL::CudaBackend
