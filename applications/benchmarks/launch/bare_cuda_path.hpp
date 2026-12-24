/**************************************************************************/
/* bare_cuda_path.hpp                                                     */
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
 * @file bare_cuda_path.hpp
 * @brief Declares the path that calls the CUDA driver and nothing else.
 * @author Mustafa Garip
 * @see applications/benchmarks/launch/README.md
 */

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

#include <SushiSYCL/cuda/cuda_library.hpp>

#include "launch_path.hpp"

namespace LaunchBenchmark
{
    /// @brief Says what the loop launches and where.
    struct BareCudaLaunch
    {
            std::array<std::uint8_t, 16> uuid{}; /**< Names the device to CUDA. */
            std::size_t argument_size = 8;       /**< Counts the bytes of the kernel's argument. */
            std::size_t group_size = 64;         /**< Counts the work-items of its one group. */
    };

    /**
     * @brief Returns a loop over `cuLaunchKernel` of @p driver on a stream of its own.
     *
     * The calling thread keeps the primary context of the device, so it launches from there alone.
     *
     * @return Null, with a line on stderr, without a driver or when it refuses a step.
     */
    [[nodiscard]] std::unique_ptr<LaunchPath>
    open_bare_cuda_path(const SushiSYCL::CudaBackend::LoadedCudaApi& driver,
                        const BareCudaLaunch& launch);
} // namespace LaunchBenchmark
