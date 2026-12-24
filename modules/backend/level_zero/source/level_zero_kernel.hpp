/**************************************************************************/
/* level_zero_kernel.hpp                                                  */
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
 * @file level_zero_kernel.hpp
 * @brief Declares one kernel of a SPIR-V module.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>
#include <memory>
#include <mutex>
#include <string_view>

#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/kernel_slots/kernel_facts.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/result.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Owns a kernel; the driver keeps the arguments of the next launch in it, so launches
    /// of one kernel take turns.
    class LevelZeroKernel final
    {
        public:
            /// @brief Creates the kernel @p name of @p module.
            [[nodiscard]] static Result<std::unique_ptr<LevelZeroKernel>>
            create(const LevelZeroApi& api, void* module, std::string_view name);

            LevelZeroKernel(const LevelZeroKernel&) = delete;
            LevelZeroKernel& operator=(const LevelZeroKernel&) = delete;
            LevelZeroKernel(LevelZeroKernel&&) = delete;
            LevelZeroKernel& operator=(LevelZeroKernel&&) = delete;
            ~LevelZeroKernel();

            /// @brief Gives @p launch of this kernel to the command list @p list.
            Status launch(void* list, const GpuBackend::GridLaunch& launch);

            /// @brief Returns how the kernel runs on the device.
            [[nodiscard]] Result<Runtime::KernelFacts> describe() const;

            /// @brief Returns how many groups of the sizes of @p launch the device runs at once.
            [[nodiscard]] Result<std::uint64_t>
            resident_groups(const GpuBackend::GridLaunch& launch);

            /// @brief Gives @p launch to @p list with all its groups at once.
            Status launch_together(void* list, const GpuBackend::GridLaunch& launch);

        private:
            /// @brief Takes over @p kernel.
            LevelZeroKernel(const LevelZeroApi& api, void* kernel) noexcept;

            /// @brief Lets the kernel reach USM behind pointers and asks for its arguments.
            Status prepare();

            /// @brief Sets the size and the local memory of the groups of @p launch.
            Status set_groups(const GpuBackend::GridLaunch& launch);

            /// @brief Sets the size of the groups and the arguments of @p launch.
            Status set_up(const GpuBackend::GridLaunch& launch);

            const LevelZeroApi& api_;
            void* kernel_;
            bool has_local_argument_ = false;
            std::mutex mutex_;
    };
} // namespace SushiSYCL::LevelZeroBackend
