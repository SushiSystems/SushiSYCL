/**************************************************************************/
/* cooperative_calls.hpp                                                  */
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
 * @file cooperative_calls.hpp
 * @brief Declares the calls that launch work-groups which wait for each other.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Runs all groups of a launch at once; any thread may call it.
    class CooperativeCalls
    {
        public:
            virtual ~CooperativeCalls() = default;

            /// @brief Returns whether the device can.
            [[nodiscard]] virtual bool has_cooperative_launch() const noexcept = 0;

            /// @brief Returns how many groups of the kernel, the sizes and the local memory of
            /// @p launch the device runs at once.
            [[nodiscard]] virtual Result<std::uint64_t>
            resident_groups(const GridLaunch& launch) = 0;

            /// @brief Launches as `StreamCalls::launch` does, with every group at once.
            /// @pre @p launch has no more groups than `resident_groups` returns.
            virtual Status launch_together(StreamHandle stream, const GridLaunch& launch) = 0;
    };
} // namespace SushiSYCL::GpuBackend
