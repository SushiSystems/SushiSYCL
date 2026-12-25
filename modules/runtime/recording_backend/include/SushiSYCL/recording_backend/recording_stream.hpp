/**************************************************************************/
/* recording_stream.hpp                                                   */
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
 * @file recording_stream.hpp
 * @brief Declares a stream that writes its commands down and runs none.
 * @author Mustafa Garip
 * @see modules/runtime/recording_backend/README.md
 */

#pragma once

#include <cstddef>
#include <string>

#include <SushiSYCL/backend_interface/own_object.hpp>
#include <SushiSYCL/backend_interface/stream.hpp>
#include <SushiSYCL/recording_backend/recording.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::RecordingBackend
{
    /// @brief Adds a line to the recording per command and answers as the recording says.
    class RecordingStream final : public Runtime::OwnObject<RecordingStream, Runtime::Stream>
    {
        public:
            /// @brief Writes to @p recording, which outlives the stream.
            explicit RecordingStream(Recording& recording) noexcept;

            Status launch(const Runtime::KernelLaunch& launch) override;
            Status copy(void* destination, const void* source, std::size_t size) override;
            Status copy_strided(const Runtime::StridedCopy& copy) override;
            Status set(void* destination, Runtime::SetPattern pattern, std::size_t count) override;
            Status wait_for(const Runtime::Marker& marker) override;
            Status record(Runtime::Marker& marker) override;
            Status synchronise() override;

        private:
            /// @brief Writes @p call down and returns the next answer.
            Status note(std::string call);

            /// @brief Writes down that @p action was asked of @p marker and returns the next answer.
            Status note(const std::string& action, const Runtime::Marker& marker);

            Recording& recording_;
    };
} // namespace SushiSYCL::RecordingBackend
