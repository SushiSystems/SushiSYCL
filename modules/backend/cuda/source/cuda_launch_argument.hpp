/**************************************************************************/
/* cuda_launch_argument.hpp                                               */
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
 * @file cuda_launch_argument.hpp
 * @brief Declares CudaLaunchArgument, the kernel object as CUDA's driver takes it.
 * @author Mustafa Garip
 * @see modules/backend/cuda/README.md
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiSYCL/cuda/driver_api.hpp>
#include <SushiSYCL/gpu_driver/command_calls.hpp>

#include "cuda_addresses.hpp"

namespace SushiSYCL::CudaBackend
{
    /// @brief Describes the one argument of a kernel, its object, by its bytes.
    class CudaLaunchArgument final
    {
        public:
            /// @brief Points to the kernel object of @p launch.
            explicit CudaLaunchArgument(const GpuBackend::GridLaunch& launch) noexcept
                : size_(launch.argument_size),
                  extra_{pointer_of(K_LAUNCH_BUFFER), const_cast<void*>(launch.argument),
                         pointer_of(K_LAUNCH_SIZE), &size_, pointer_of(K_LAUNCH_END)}
            {
            }

            CudaLaunchArgument(const CudaLaunchArgument&) = delete;
            CudaLaunchArgument& operator=(const CudaLaunchArgument&) = delete;
            CudaLaunchArgument(CudaLaunchArgument&&) = delete;
            CudaLaunchArgument& operator=(CudaLaunchArgument&&) = delete;
            ~CudaLaunchArgument() = default;

            /// @brief Returns the list the driver reads, valid while the object lives.
            [[nodiscard]] void** extra() noexcept
            {
                return extra_.data();
            }

        private:
            std::size_t size_;
            std::array<void*, 5> extra_;
    };
} // namespace SushiSYCL::CudaBackend
