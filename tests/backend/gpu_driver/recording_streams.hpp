/**************************************************************************/
/* recording_streams.hpp                                                  */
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
 * @file recording_streams.hpp
 * @brief Declares streams that write their commands down.
 * @author Mustafa Garip
 * @see tests/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiSYCL/gpu_driver/stream_calls.hpp>

#include "driver_record.hpp"

/// @brief Writes every command to a `DriverRecord`, and "close" when the driver it leads ends.
class RecordingStreams final : public SushiSYCL::GpuBackend::StreamCalls
{
        using Status = SushiSYCL::Status;
        using StreamHandle = SushiSYCL::GpuBackend::StreamHandle;
        using EventHandle = SushiSYCL::GpuBackend::EventHandle;

    public:
        /// @brief Writes to @p record, which outlives the object.
        explicit RecordingStreams(DriverRecord& record) : record_(record)
        {
        }

        RecordingStreams(const RecordingStreams&) = delete;
        RecordingStreams& operator=(const RecordingStreams&) = delete;
        RecordingStreams(RecordingStreams&&) = delete;
        RecordingStreams& operator=(RecordingStreams&&) = delete;

        ~RecordingStreams() override
        {
            record_.calls.emplace_back("close");
        }

        SushiSYCL::Runtime::GridLimits grid_limits() const noexcept override
        {
            return {{8, 8, 1000}, {~0ULL, ~0ULL, ~0ULL}};
        }

        SushiSYCL::Result<StreamHandle> create_stream() override
        {
            return record_.create<StreamHandle>("create_stream");
        }

        void destroy_stream(StreamHandle) noexcept override
        {
            static_cast<void>(record_.note("destroy_stream"));
        }

        Status synchronise(StreamHandle) override
        {
            return record_.note("synchronise");
        }

        Status launch(StreamHandle, const SushiSYCL::GpuBackend::GridLaunch& launch) override
        {
            record_.launch = launch;
            return record_.note("launch");
        }

        Status copy(StreamHandle, void*, const void*, std::size_t size) override
        {
            return record_.note("copy", " " + std::to_string(size));
        }

        Status copy_rows(StreamHandle, const SushiSYCL::GpuBackend::RowCopy& rows) override
        {
            record_.rows = rows;
            return record_.note("copy_rows", " " + std::to_string(rows.row_count) + "x" +
                                                 std::to_string(rows.row_size));
        }

        Status set(StreamHandle, void*, SushiSYCL::Runtime::SetPattern pattern,
                   std::size_t count) override
        {
            return record_.note("set",
                                " " + std::to_string(count) + "x" + std::to_string(pattern.size));
        }

        Status wait_for(StreamHandle, EventHandle) override
        {
            return record_.note("wait_for");
        }

        Status record(StreamHandle, EventHandle) override
        {
            return record_.note("record");
        }

    private:
        DriverRecord& record_;
};
