/**************************************************************************/
/* gpu_stream.hpp                                                         */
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
 * @file gpu_stream.hpp
 * @brief Declares the stream over a stream of a GPU's driver.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <cstddef>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/gpu_driver/stream_calls.hpp>
#include <SushiSYCL/status/result.hpp>

#include "split_commands.hpp"

namespace SushiSYCL::GpuBackend
{
    /// @brief Owns one stream of the driver and gives it the commands.
    class GpuStream final : public Runtime::OwnObject<GpuStream, Runtime::Stream>
    {
        public:
            /// @brief Takes over @p stream of @p calls.
            GpuStream(StreamCalls& calls, StreamHandle stream) noexcept;
            GpuStream(const GpuStream&) = delete;
            GpuStream& operator=(const GpuStream&) = delete;
            GpuStream(GpuStream&&) = delete;
            GpuStream& operator=(GpuStream&&) = delete;
            ~GpuStream() override;

            Status launch(const Runtime::KernelLaunch& launch) override;
            Status copy(void* destination, const void* source, std::size_t size) override;
            Status copy_strided(const Runtime::StridedCopy& copy) override;
            Status set(void* destination, Runtime::SetPattern pattern, std::size_t count) override;
            Status wait_for(const Runtime::Marker& marker) override;
            Status record(Runtime::Marker& marker) override;
            Status synchronise() override;

            /// @brief Returns the stream of the driver.
            [[nodiscard]] StreamHandle handle() const noexcept;

        private:
            StreamCalls& calls_;
            StreamHandle stream_;
            SplitCommands commands_;
    };

    /// @brief Returns the driver's stream behind @p stream.
    /// @return `Status::ForeignObject` for a stream another backend made.
    [[nodiscard]] Result<StreamHandle> driver_stream_of(Runtime::Stream& stream) noexcept;
} // namespace SushiSYCL::GpuBackend
