/**************************************************************************/
/* list_commands.hpp                                                      */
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
 * @file list_commands.hpp
 * @brief Declares ListCommands, which gives commands to a command list.
 * @author Mustafa Garip
 * @see modules/backend/level_zero/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/driver_graph.hpp>
#include <SushiSYCL/level_zero/driver_api.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::LevelZeroBackend
{
    /// @brief Gives commands to one command list, be it immediate or filled for later.
    class ListCommands final
    {
        public:
            /// @brief Gives commands to @p list, which outlives the object.
            ListCommands(const LevelZeroApi& api, void* list) noexcept;

            /// @brief Gives a launch, whose kernel object is copied.
            Status launch(const GpuBackend::GridLaunch& launch);

            /// @brief Gives a copy of bytes.
            Status copy(const GpuBackend::ByteCopy& copy);

            /// @brief Gives a copy of rows.
            Status copy_rows(const GpuBackend::RowCopy& rows);

            /// @brief Gives the writing of one element over and over.
            Status set(const GpuBackend::ByteSet& set);

        private:
            const LevelZeroApi& api_;
            void* list_;
    };
} // namespace SushiSYCL::LevelZeroBackend
