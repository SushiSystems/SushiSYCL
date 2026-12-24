/**************************************************************************/
/* split_commands.hpp                                                     */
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
 * @file split_commands.hpp
 * @brief Splits commands of the runtime into those a driver takes.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/backend_interface/kernel_launch.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/backend_interface/strided_copy.hpp>
#include <SushiSYCL/gpu_driver/command_calls.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Gives commands of the runtime to one stream; one without work gives nothing.
    class SplitCommands final
    {
        public:
            /// @brief Gives them to @p stream of @p calls, which outlives the object.
            SplitCommands(CommandCalls& calls, StreamHandle stream) noexcept;

            /// @brief Launches a kernel, or refuses a launch over the limits of the device.
            Status launch(const Runtime::KernelLaunch& launch);

            /// @brief Copies @p size bytes.
            Status copy(void* destination, const void* source, std::size_t size);

            /// @brief Copies rows of slices, with one command if the driver has one for them.
            Status copy_strided(const Runtime::StridedCopy& copy);

            /// @brief Writes @p pattern @p count times.
            Status set(void* destination, Runtime::SetPattern pattern, std::size_t count);

        private:
            /// @brief Copies @p rows, one by one where a stride is more than the driver takes.
            Status copy_rows(const RowCopy& rows);

            CommandCalls& calls_;
            StreamHandle stream_;
    };
} // namespace SushiSYCL::GpuBackend
