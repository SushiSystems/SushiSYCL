/**************************************************************************/
/* hip_launch_argument.hpp                                                */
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
 * @file hip_launch_argument.hpp
 * @brief Declares HipLaunchArgument, the kernel object as HIP takes it.
 * @author Mustafa Garip
 * @see modules/backend/hip/README.md
 */

#pragma once

#include <array>
#include <cstddef>

#include <SushiSYCL/gpu_driver/command_calls.hpp>
#include <SushiSYCL/hip/driver_api.hpp>

namespace SushiSYCL::HipBackend
{
    /// @brief Describes the one argument of a kernel, its object, by its bytes.
    class HipLaunchArgument final
    {
        public:
            /// @brief Points to the kernel object of @p launch.
            explicit HipLaunchArgument(const GpuBackend::GridLaunch& launch) noexcept
                : size_(launch.argument_size),
                  extra_{reinterpret_cast<void*>(K_LAUNCH_BUFFER),
                         const_cast<void*>(launch.argument), reinterpret_cast<void*>(K_LAUNCH_SIZE),
                         &size_, reinterpret_cast<void*>(K_LAUNCH_END)}
            {
            }

            HipLaunchArgument(const HipLaunchArgument&) = delete;
            HipLaunchArgument& operator=(const HipLaunchArgument&) = delete;
            HipLaunchArgument(HipLaunchArgument&&) = delete;
            HipLaunchArgument& operator=(HipLaunchArgument&&) = delete;
            ~HipLaunchArgument() = default;

            /// @brief Returns the list the driver reads, valid while the object lives.
            [[nodiscard]] void** extra() noexcept
            {
                return extra_.data();
            }

        private:
            std::size_t size_;
            std::array<void*, 5> extra_;
    };
} // namespace SushiSYCL::HipBackend
