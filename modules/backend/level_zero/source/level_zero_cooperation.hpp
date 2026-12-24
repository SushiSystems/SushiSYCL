/**************************************************************************/
/* level_zero_cooperation.hpp                                             */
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
 * @file level_zero_cooperation.hpp
 * @brief Declares the calls that launch groups which wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Launches groups that wait for each other on engines that can.
    class LevelZeroCooperation final : public GpuBackend::CooperativeCalls
    {
        public:
            [[nodiscard]] Result<std::uint64_t>
            resident_groups(const GpuBackend::GridLaunch& launch) override;
            Status launch_together(GpuBackend::StreamHandle stream,
                                   const GpuBackend::GridLaunch& launch) override;
    };
} // namespace SushiSYCL::LevelZeroBackend
