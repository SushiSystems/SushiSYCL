/**************************************************************************/
/* recording_cooperation.hpp                                              */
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
 * @file recording_cooperation.hpp
 * @brief Declares launches of all groups at once that are written down.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstdint>

#include <SushiSYCL/gpu_driver/cooperative_calls.hpp>

#include "driver_record.hpp"

/// @brief Answers from a `DriverRecord` how many groups run at once and writes the launches down.
class RecordingCooperation final : public SushiSYCL::GpuBackend::CooperativeCalls
{
        using GridLaunch = SushiSYCL::GpuBackend::GridLaunch;

    public:
        /// @brief Writes to @p record, which outlives the object.
        explicit RecordingCooperation(DriverRecord& record) : record_(record)
        {
        }

        SushiSYCL::Result<std::uint64_t> resident_groups(const GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.resident_groups;
        }

        SushiSYCL::Status launch_together(SushiSYCL::GpuBackend::StreamHandle,
                                          const GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.note("launch_together");
        }

    private:
        DriverRecord& record_;
};
