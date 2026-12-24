/**************************************************************************/
/* stream_calls.hpp                                                       */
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
 * @file stream_calls.hpp
 * @brief Declares the calls of a GPU's driver that give commands to a stream.
 * @author Mustafa Garip
 * @see modules/backend/gpu_driver/README.md
 */

#pragma once

#include <SushiSYCL/gpu_driver/command_calls.hpp>
#include <SushiSYCL/gpu_driver/driver_handles.hpp>
#include <SushiSYCL/status/result.hpp>
#include <SushiSYCL/status/status.hpp>

namespace SushiSYCL::GpuBackend
{
    /// @brief Makes the streams of one device and puts them in order; its calls behave as those of
    /// `CommandCalls` do.
    class StreamCalls : public CommandCalls
    {
        public:
            /// @brief Creates a stream that waits for no other one.
            [[nodiscard]] virtual Result<StreamHandle> create_stream() = 0;

            /// @brief Destroys @p stream.
            /// @pre Every command of the stream has ended.
            virtual void destroy_stream(StreamHandle stream) noexcept = 0;

            /// @brief Blocks the calling thread until @p stream has run every command.
            virtual Status synchronise(StreamHandle stream) = 0;

            /// @brief Holds the commands that follow in @p stream until @p event is reached.
            virtual Status wait_for(StreamHandle stream, EventHandle event) = 0;

            /// @brief Records @p event behind the commands of @p stream.
            virtual Status record(StreamHandle stream, EventHandle event) = 0;
    };
} // namespace SushiSYCL::GpuBackend
